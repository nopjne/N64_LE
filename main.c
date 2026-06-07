#include <libdragon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "be_cart.h"

#define LINE_H 12
#define TEST_BUF_OFFS   16
#define TEST_BUF_BYTES  16
#define TEST_BUF_SIZE   (TEST_BUF_OFFS + TEST_BUF_BYTES)

static uint8_t test_buf[TEST_BUF_SIZE] __attribute__((aligned(16)));

typedef struct {
    uint64_t ldl_ldr_be0;
    uint64_t ldl_ldr_be1;
    uint32_t lb_be0[BE_LB_OFFS];
    uint32_t lb_be1[BE_LB_OFFS];
    uint32_t lh_be0[BE_LH_OFFS];
    uint32_t lh_be1[BE_LH_OFFS];
    uint32_t lw_be0[BE_LW_OFFS];
    uint32_t lw_be1[BE_LW_OFFS];
    uint64_t ld_be0;
    uint64_t ld_be1;
} be_expected_t;

static be_load_test_fn be_cart_entry(void)
{
    phys_addr_t phys = BE_CART_PHYS_BASE + BE_CART_ROM_OFFSET;
    return (be_load_test_fn)VirtualUncachedAddr(phys);
}

static uint32_t cp0_config_be(void)
{
    uint32_t cfg;

    __asm__ volatile("mfc0 %0, $16" : "=r"(cfg));
    return (cfg >> 15) & 1u;
}

static void compute_expected(be_expected_t *exp)
{
    exp->ldl_ldr_be0 = 0x0405060700010203ull;
    exp->ldl_ldr_be1 = 0x0700000000000000ull;

    exp->lb_be0[0] = 0x03;
    exp->lb_be0[1] = 0x02;
    exp->lb_be0[2] = 0x01;
    exp->lb_be0[3] = 0x00;
    exp->lb_be0[4] = 0x07;
    exp->lb_be0[5] = 0x06;
    exp->lb_be0[6] = 0x05;
    exp->lb_be0[7] = 0x04;

    exp->lb_be1[0] = 0x00;
    exp->lb_be1[1] = 0x01;
    exp->lb_be1[2] = 0x02;
    exp->lb_be1[3] = 0x03;
    exp->lb_be1[4] = 0x04;
    exp->lb_be1[5] = 0x05;
    exp->lb_be1[6] = 0x06;
    exp->lb_be1[7] = 0x07;

    exp->lh_be0[0] = 0x0203;
    exp->lh_be0[1] = 0x0001;
    exp->lh_be0[2] = 0x0607;
    exp->lh_be0[3] = 0x0405;

    exp->lh_be1[0] = 0x0001;
    exp->lh_be1[1] = 0x0203;
    exp->lh_be1[2] = 0x0405;
    exp->lh_be1[3] = 0x0607;

    exp->lw_be0[0] = 0x00010203; // This is weird since it matches BE1
    exp->lw_be0[1] = 0x04050607; // This is weird since it matches BE1
    exp->lw_be1[0] = 0x00010203;
    exp->lw_be1[1] = 0x04050607;

    exp->ld_be0 = 0x0405060700010203ull;
    exp->ld_be1 = 0x0001020304050607ull;
}

static void draw_line(surface_t *disp, int x, int *y, const char *buf)
{
    int lines = 1;
    const char *p;

    graphics_draw_text(disp, x, *y, buf);
    for (p = buf; *p; p++) {
        if (*p == '\n')
            lines++;
    }
    *y += LINE_H * lines;
}

static void draw_check_line(surface_t *disp, int x, int *y,
    const char *exp_text, int pass)
{
    char buf[128];

    snprintf(buf, sizeof(buf), "exp %s %s", exp_text, pass ? "PASS" : "FAIL");
    draw_line(disp, x, y, buf);
}

static void draw_results(const be_load_result_t *res, void *cart_fn,
    const be_expected_t *exp)
{
    surface_t *disp;
    char buf[128];
    int x = 8;
    int y = 8;
    int i;
    int pass;
    uint32_t bg = graphics_make_color(0x18, 0x18, 0x28, 0xFF);
    uint32_t fg = graphics_make_color(0xE0, 0xE0, 0xE0, 0xFF);

    disp = display_get();
    if (!disp)
        return;

    graphics_draw_box(disp, 0, 0, display_get_width(), display_get_height(), bg);
    graphics_set_color(fg, bg);
    graphics_set_default_font();

    draw_line(disp, x, &y, "BE load tests (no RE)");
    snprintf(buf, sizeof(buf), "fn %08X err=%u",
        (unsigned)(uintptr_t)cart_fn, (unsigned)res->err);
    draw_line(disp, x, &y, buf);
    draw_check_line(disp, x, &y, "err=0", res->err == 0);

    snprintf(buf, sizeof(buf), "LDL BE0 %08X%08X BE1 %08X%08X",
        (unsigned)(res->ldl_ldr_be0 >> 32), (unsigned)res->ldl_ldr_be0,
        (unsigned)(res->ldl_ldr_be1 >> 32), (unsigned)res->ldl_ldr_be1);
    draw_line(disp, x, &y, buf);
    pass = res->ldl_ldr_be0 == exp->ldl_ldr_be0
        && res->ldl_ldr_be1 == exp->ldl_ldr_be1;
    snprintf(buf, sizeof(buf), "BE0 %08X%08X BE1 %08X%08X",
        (unsigned)(exp->ldl_ldr_be0 >> 32), (unsigned)exp->ldl_ldr_be0,
        (unsigned)(exp->ldl_ldr_be1 >> 32), (unsigned)exp->ldl_ldr_be1);
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "LB0 ");
    for (i = 0; i < 8; i++) {
        char t[8];
        snprintf(t, sizeof(t), "%02X ", (unsigned)(res->lb_be0[i] & 0xFFu));
        strncat(buf, t, sizeof(buf) - strlen(buf) - 1);
    }
    draw_line(disp, x, &y, buf);
    pass = 1;
    buf[0] = '\0';
    for (i = 0; i < 8; i++) {
        char t[8];
        if ((res->lb_be0[i] & 0xFFu) != (exp->lb_be0[i] & 0xFFu))
            pass = 0;
        snprintf(t, sizeof(t), "%02X ", (unsigned)(exp->lb_be0[i] & 0xFFu));
        strncat(buf, t, sizeof(buf) - strlen(buf) - 1);
    }
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "LB1 ");
    for (i = 0; i < 8; i++) {
        char t[8];
        snprintf(t, sizeof(t), "%02X ", (unsigned)(res->lb_be1[i] & 0xFFu));
        strncat(buf, t, sizeof(buf) - strlen(buf) - 1);
    }
    draw_line(disp, x, &y, buf);
    pass = 1;
    buf[0] = '\0';
    for (i = 0; i < 8; i++) {
        char t[8];
        if ((res->lb_be1[i] & 0xFFu) != (exp->lb_be1[i] & 0xFFu))
            pass = 0;
        snprintf(t, sizeof(t), "%02X ", (unsigned)(exp->lb_be1[i] & 0xFFu));
        strncat(buf, t, sizeof(buf) - strlen(buf) - 1);
    }
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "LH0 %04X %04X %04X %04X",
        (unsigned)(res->lh_be0[0] & 0xFFFFu),
        (unsigned)(res->lh_be0[1] & 0xFFFFu),
        (unsigned)(res->lh_be0[2] & 0xFFFFu),
        (unsigned)(res->lh_be0[3] & 0xFFFFu));
    draw_line(disp, x, &y, buf);
    pass = 1;
    for (i = 0; i < 4; i++) {
        if ((res->lh_be0[i] & 0xFFFFu) != (exp->lh_be0[i] & 0xFFFFu))
            pass = 0;
    }
    snprintf(buf, sizeof(buf), "%04X %04X %04X %04X",
        (unsigned)(exp->lh_be0[0] & 0xFFFFu),
        (unsigned)(exp->lh_be0[1] & 0xFFFFu),
        (unsigned)(exp->lh_be0[2] & 0xFFFFu),
        (unsigned)(exp->lh_be0[3] & 0xFFFFu));
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "LH1 %04X %04X %04X %04X",
        (unsigned)(res->lh_be1[0] & 0xFFFFu),
        (unsigned)(res->lh_be1[1] & 0xFFFFu),
        (unsigned)(res->lh_be1[2] & 0xFFFFu),
        (unsigned)(res->lh_be1[3] & 0xFFFFu));
    draw_line(disp, x, &y, buf);
    pass = 1;
    for (i = 0; i < 4; i++) {
        if ((res->lh_be1[i] & 0xFFFFu) != (exp->lh_be1[i] & 0xFFFFu))
            pass = 0;
    }
    snprintf(buf, sizeof(buf), "%04X %04X %04X %04X",
        (unsigned)(exp->lh_be1[0] & 0xFFFFu),
        (unsigned)(exp->lh_be1[1] & 0xFFFFu),
        (unsigned)(exp->lh_be1[2] & 0xFFFFu),
        (unsigned)(exp->lh_be1[3] & 0xFFFFu));
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "LW0 %08X %08X LW1 %08X %08X",
        (unsigned)res->lw_be0[0], (unsigned)res->lw_be0[1],
        (unsigned)res->lw_be1[0], (unsigned)res->lw_be1[1]);
    draw_line(disp, x, &y, buf);
    pass = res->lw_be0[0] == exp->lw_be0[0]
        && res->lw_be0[1] == exp->lw_be0[1]
        && res->lw_be1[0] == exp->lw_be1[0]
        && res->lw_be1[1] == exp->lw_be1[1];
    snprintf(buf, sizeof(buf),
        "LW0 %08X %08X LW1 %08X %08X",
        (unsigned)exp->lw_be0[0], (unsigned)exp->lw_be0[1],
        (unsigned)exp->lw_be1[0], (unsigned)exp->lw_be1[1]);
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "LD0 %08X%08X LD1 %08X%08X",
        (unsigned)(res->ld_be0 >> 32), (unsigned)res->ld_be0,
        (unsigned)(res->ld_be1 >> 32), (unsigned)res->ld_be1);
    draw_line(disp, x, &y, buf);
    pass = res->ld_be0 == exp->ld_be0 && res->ld_be1 == exp->ld_be1;
    snprintf(buf, sizeof(buf), "LD0 %08X%08X LD1 %08X%08X",
        (unsigned)(exp->ld_be0 >> 32), (unsigned)exp->ld_be0,
        (unsigned)(exp->ld_be1 >> 32), (unsigned)exp->ld_be1);
    draw_check_line(disp, x, &y, buf, pass);

    snprintf(buf, sizeof(buf), "cfg BE0=%u BE1=%u rb=%u",
        (unsigned)((res->cfg_after_clear >> 15) & 1u),
        (unsigned)((res->cfg_after_set >> 15) & 1u),
        (unsigned)cp0_config_be());
    draw_line(disp, x, &y, buf);
    pass = ((res->cfg_after_clear >> 15) & 1u) == 0u
        && ((res->cfg_after_set >> 15) & 1u) == 1u
        && cp0_config_be() == ((res->cfg0 >> 15) & 1u);
    snprintf(buf, sizeof(buf), "BE0=0 BE1=1 rb=%u",
        (unsigned)((res->cfg0 >> 15) & 1u));
    draw_check_line(disp, x, &y, buf, pass);

    if (disp->buffer)
        data_cache_hit_writeback(disp->buffer, disp->stride * disp->height);
    display_show(disp);
}

int main(void)
{
    static be_load_result_t res __attribute__((aligned(16)));
    be_expected_t exp;
    be_load_test_fn fn;
    int i;

    timer_init();

    for (i = 0; i < TEST_BUF_OFFS; i++)
        test_buf[i] = (uint8_t)(0xF0 + i);
    for (i = 0; i < TEST_BUF_BYTES; i++)
        test_buf[TEST_BUF_OFFS + i] = (uint8_t)i;

    data_cache_hit_writeback(test_buf, TEST_BUF_SIZE);
    data_cache_hit_invalidate(test_buf, TEST_BUF_SIZE);
    compute_expected(&exp);

    fn = be_cart_entry();
    fn(UncachedAddr(test_buf + TEST_BUF_OFFS), UncachedAddr(&res));
    data_cache_hit_invalidate(&res, BE_LOAD_RESULT_CACHE_BYTES);

    rdpq_init();
    display_init(RESOLUTION_640x480, DEPTH_16_BPP, 1, GAMMA_NONE, ANTIALIAS_RESAMPLE);
    joypad_init();
    wait_ms(100);

    draw_results((const be_load_result_t *)UncachedAddr(&res), (void *)fn, &exp);

    for (;;)
        wait_ms(1000);

    return 0;
}
