#include <libdragon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "be_cart.h"

#define LINE_H 12
#define DRAW_BUF_SIZE 192
#define TEST_BUF_OFFS   16
#define TEST_BUF_BYTES  16
#define TEST_BUF_SIZE   (TEST_BUF_OFFS + TEST_BUF_BYTES)
#define SB_UNC_REGION_OFFS  0
#define SB_UNC_REGION_BYTES 16
#define SB_STORE_OFFS       0xC

static uint8_t test_buf[TEST_BUF_SIZE] __attribute__((aligned(16)));
static char draw_line_buf[DRAW_BUF_SIZE];
static char draw_exp_buf[DRAW_BUF_SIZE];
static char draw_check_buf[DRAW_BUF_SIZE];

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
    uint8_t sb_cached[TEST_BUF_BYTES];
    uint8_t sb_uncached[SB_UNC_REGION_BYTES];
} be_expected_t;

static be_expected_t expected;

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

    exp->lw_be0[0] = 0x00010203; // From HW LW LE matches BE .. this is strange.
    exp->lw_be0[1] = 0x04050607; // ^
    exp->lw_be1[0] = 0x00010203;
    exp->lw_be1[1] = 0x04050607;

    exp->ld_be0 = 0x0405060700010203ull;
    exp->ld_be1 = 0x0001020304050607ull;

    exp->sb_cached[0] = 0x04;
    exp->sb_cached[1] = 0x05;
    exp->sb_cached[2] = 0x06;
    exp->sb_cached[3] = 0x07;
    exp->sb_cached[4] = 0x00;
    exp->sb_cached[5] = 0x01;
    exp->sb_cached[6] = 0x02;
    exp->sb_cached[7] = 0x03;
    exp->sb_cached[8] = 0x0C;
    exp->sb_cached[9] = 0x0D;
    exp->sb_cached[10] = 0x0E;
    exp->sb_cached[11] = 0xC8; // 0x0F
    exp->sb_cached[12] = 0x08;
    exp->sb_cached[13] = 0x09;
    exp->sb_cached[14] = 0x0A;
    exp->sb_cached[15] = 0xC9; // 0x0B

    exp->sb_uncached[0] = 0xF0;
    exp->sb_uncached[1] = 0xF1;
    exp->sb_uncached[2] = 0xF2;
    exp->sb_uncached[3] = 0xF3;
    exp->sb_uncached[4] = 0xF4;
    exp->sb_uncached[5] = 0xF5;
    exp->sb_uncached[6] = 0xF6;
    exp->sb_uncached[7] = 0xF7;
    exp->sb_uncached[8] = 0xF8;
    exp->sb_uncached[9] = 0xF9;
    exp->sb_uncached[10] = 0xFA;
    exp->sb_uncached[11] = 0xFB;
    exp->sb_uncached[12] = 0x00; // C8 is written here but only 0 gets shown. Could be caching issue.
    exp->sb_uncached[13] = 0xFD;
    exp->sb_uncached[14] = 0xFE;
    exp->sb_uncached[15] = 0xFF;
}

static void draw_line(surface_t *disp, int x, int *y, const char *text)
{
    int lines = 1;
    const char *p;

    graphics_draw_text(disp, x, *y, text);
    for (p = text; *p; p++) {
        if (*p == '\n')
            lines++;
    }
    *y += LINE_H * lines;
}

static void draw_check_line(surface_t *disp, int x, int *y,
    const char *exp_text, int pass)
{
    snprintf(draw_check_buf, sizeof(draw_check_buf), "exp %s %s",
        exp_text, pass ? "PASS" : "FAIL");
    draw_line(disp, x, y, draw_check_buf);
}

static void buf_append_hex_byte(char *buf, size_t buf_size, uint8_t value)
{
    size_t len = strlen(buf);
    if (len + 4 >= buf_size)
        return;
    snprintf(buf + len, buf_size - len, "%02X ", (unsigned)value);
}

static void draw_hex_line(surface_t *disp, int x, int *y,
    const char *label, const uint8_t *bytes, int n)
{
    int i;

    snprintf(draw_line_buf, sizeof(draw_line_buf), "%s", label);
    for (i = 0; i < n; i++)
        buf_append_hex_byte(draw_line_buf, sizeof(draw_line_buf), bytes[i]);
    draw_line(disp, x, y, draw_line_buf);
}

static void draw_hex_check(surface_t *disp, int x, int *y,
    const uint8_t *got, const uint8_t *want, int n)
{
    int i;
    int pass = 1;

    draw_exp_buf[0] = '\0';
    for (i = 0; i < n; i++) {
        if (got[i] != want[i])
            pass = 0;
        buf_append_hex_byte(draw_exp_buf, sizeof(draw_exp_buf), want[i]);
    }
    draw_check_line(disp, x, y, draw_exp_buf, pass);
}

static void draw_lb_results(surface_t *disp, int x, int *y,
    const be_load_result_t *res, const be_expected_t *exp)
{
    int i;
    int pass;

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LB0 ");
    for (i = 0; i < 8; i++)
        buf_append_hex_byte(draw_line_buf, sizeof(draw_line_buf),
            (uint8_t)(res->lb_be0[i] & 0xFFu));
    draw_line(disp, x, y, draw_line_buf);

    pass = 1;
    draw_exp_buf[0] = '\0';
    for (i = 0; i < 8; i++) {
        if ((res->lb_be0[i] & 0xFFu) != (exp->lb_be0[i] & 0xFFu))
            pass = 0;
        buf_append_hex_byte(draw_exp_buf, sizeof(draw_exp_buf),
            (uint8_t)(exp->lb_be0[i] & 0xFFu));
    }
    draw_check_line(disp, x, y, draw_exp_buf, pass);

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LB1 ");
    for (i = 0; i < 8; i++)
        buf_append_hex_byte(draw_line_buf, sizeof(draw_line_buf),
            (uint8_t)(res->lb_be1[i] & 0xFFu));
    draw_line(disp, x, y, draw_line_buf);

    pass = 1;
    draw_exp_buf[0] = '\0';
    for (i = 0; i < 8; i++) {
        if ((res->lb_be1[i] & 0xFFu) != (exp->lb_be1[i] & 0xFFu))
            pass = 0;
        buf_append_hex_byte(draw_exp_buf, sizeof(draw_exp_buf),
            (uint8_t)(exp->lb_be1[i] & 0xFFu));
    }
    draw_check_line(disp, x, y, draw_exp_buf, pass);
}

static void draw_lh_results(surface_t *disp, int x, int *y,
    const be_load_result_t *res, const be_expected_t *exp)
{
    int i;
    int pass;

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LH0 %04X %04X %04X %04X",
        (unsigned)(res->lh_be0[0] & 0xFFFFu),
        (unsigned)(res->lh_be0[1] & 0xFFFFu),
        (unsigned)(res->lh_be0[2] & 0xFFFFu),
        (unsigned)(res->lh_be0[3] & 0xFFFFu));
    draw_line(disp, x, y, draw_line_buf);

    pass = 1;
    for (i = 0; i < 4; i++) {
        if ((res->lh_be0[i] & 0xFFFFu) != (exp->lh_be0[i] & 0xFFFFu))
            pass = 0;
    }
    snprintf(draw_exp_buf, sizeof(draw_exp_buf), "%04X %04X %04X %04X",
        (unsigned)(exp->lh_be0[0] & 0xFFFFu),
        (unsigned)(exp->lh_be0[1] & 0xFFFFu),
        (unsigned)(exp->lh_be0[2] & 0xFFFFu),
        (unsigned)(exp->lh_be0[3] & 0xFFFFu));
    draw_check_line(disp, x, y, draw_exp_buf, pass);

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LH1 %04X %04X %04X %04X",
        (unsigned)(res->lh_be1[0] & 0xFFFFu),
        (unsigned)(res->lh_be1[1] & 0xFFFFu),
        (unsigned)(res->lh_be1[2] & 0xFFFFu),
        (unsigned)(res->lh_be1[3] & 0xFFFFu));
    draw_line(disp, x, y, draw_line_buf);

    pass = 1;
    for (i = 0; i < 4; i++) {
        if ((res->lh_be1[i] & 0xFFFFu) != (exp->lh_be1[i] & 0xFFFFu))
            pass = 0;
    }
    snprintf(draw_exp_buf, sizeof(draw_exp_buf), "%04X %04X %04X %04X",
        (unsigned)(exp->lh_be1[0] & 0xFFFFu),
        (unsigned)(exp->lh_be1[1] & 0xFFFFu),
        (unsigned)(exp->lh_be1[2] & 0xFFFFu),
        (unsigned)(exp->lh_be1[3] & 0xFFFFu));
    draw_check_line(disp, x, y, draw_exp_buf, pass);
}

static void draw_sb_results(surface_t *disp, int x, int *y)
{
    draw_hex_line(disp, x, y, "SB0C",
        test_buf + TEST_BUF_OFFS, TEST_BUF_BYTES);
    draw_hex_check(disp, x, y,
        test_buf + TEST_BUF_OFFS, expected.sb_cached, TEST_BUF_BYTES);

    draw_hex_line(disp, x, y, "SB0U",
        test_buf + SB_UNC_REGION_OFFS, SB_UNC_REGION_BYTES);
    draw_hex_check(disp, x, y,
        test_buf + SB_UNC_REGION_OFFS, expected.sb_uncached,
        SB_UNC_REGION_BYTES);
}

static void draw_results(const be_load_result_t *res, void *cart_fn)
{
    surface_t *disp;
    int x = 8;
    int y = 8;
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
    snprintf(draw_line_buf, sizeof(draw_line_buf), "fn %08X err=%u",
        (unsigned)(uintptr_t)cart_fn, (unsigned)res->err);
    draw_line(disp, x, &y, draw_line_buf);
    draw_check_line(disp, x, &y, "err=0", res->err == 0);

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LDL BE0 %08X%08X BE1 %08X%08X",
        (unsigned)(res->ldl_ldr_be0 >> 32), (unsigned)res->ldl_ldr_be0,
        (unsigned)(res->ldl_ldr_be1 >> 32), (unsigned)res->ldl_ldr_be1);
    draw_line(disp, x, &y, draw_line_buf);
    pass = res->ldl_ldr_be0 == expected.ldl_ldr_be0
        && res->ldl_ldr_be1 == expected.ldl_ldr_be1;
    snprintf(draw_exp_buf, sizeof(draw_exp_buf), "BE0 %08X%08X BE1 %08X%08X",
        (unsigned)(expected.ldl_ldr_be0 >> 32), (unsigned)expected.ldl_ldr_be0,
        (unsigned)(expected.ldl_ldr_be1 >> 32), (unsigned)expected.ldl_ldr_be1);
    draw_check_line(disp, x, &y, draw_exp_buf, pass);

    draw_lb_results(disp, x, &y, res, &expected);
    draw_lh_results(disp, x, &y, res, &expected);

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LW0 %08X %08X LW1 %08X %08X",
        (unsigned)res->lw_be0[0], (unsigned)res->lw_be0[1],
        (unsigned)res->lw_be1[0], (unsigned)res->lw_be1[1]);
    draw_line(disp, x, &y, draw_line_buf);
    pass = res->lw_be0[0] == expected.lw_be0[0]
        && res->lw_be0[1] == expected.lw_be0[1]
        && res->lw_be1[0] == expected.lw_be1[0]
        && res->lw_be1[1] == expected.lw_be1[1];
    snprintf(draw_exp_buf, sizeof(draw_exp_buf),
        "%08X %08X LW1 %08X %08X",
        (unsigned)expected.lw_be0[0], (unsigned)expected.lw_be0[1],
        (unsigned)expected.lw_be1[0], (unsigned)expected.lw_be1[1]);
    draw_check_line(disp, x, &y, draw_exp_buf, pass);

    snprintf(draw_line_buf, sizeof(draw_line_buf), "LD0 %08X%08X LD1 %08X%08X",
        (unsigned)(res->ld_be0 >> 32), (unsigned)res->ld_be0,
        (unsigned)(res->ld_be1 >> 32), (unsigned)res->ld_be1);
    draw_line(disp, x, &y, draw_line_buf);
    pass = res->ld_be0 == expected.ld_be0 && res->ld_be1 == expected.ld_be1;
    snprintf(draw_exp_buf, sizeof(draw_exp_buf), "%08X%08X LD1 %08X%08X",
        (unsigned)(expected.ld_be0 >> 32), (unsigned)expected.ld_be0,
        (unsigned)(expected.ld_be1 >> 32), (unsigned)expected.ld_be1);
    draw_check_line(disp, x, &y, draw_exp_buf, pass);

    snprintf(draw_line_buf, sizeof(draw_line_buf), "cfg BE0=%u BE1=%u rb=%u",
        (unsigned)((res->cfg_after_clear >> 15) & 1u),
        (unsigned)((res->cfg_after_set >> 15) & 1u),
        (unsigned)cp0_config_be());
    draw_line(disp, x, &y, draw_line_buf);
    pass = ((res->cfg_after_clear >> 15) & 1u) == 0u
        && ((res->cfg_after_set >> 15) & 1u) == 1u
        && cp0_config_be() == ((res->cfg0 >> 15) & 1u);
    snprintf(draw_exp_buf, sizeof(draw_exp_buf), "BE0=0 BE1=1 rb=%u",
        (unsigned)((res->cfg0 >> 15) & 1u));
    draw_check_line(disp, x, &y, draw_exp_buf, pass);

    draw_sb_results(disp, x, &y);

    if (disp->buffer)
        data_cache_hit_writeback(disp->buffer, disp->stride * disp->height);
    display_show(disp);
}

int main(void)
{
    static be_load_result_t res __attribute__((aligned(16)));
    be_load_test_fn fn;
    int i;

    timer_init();

    for (i = 0; i < TEST_BUF_OFFS; i++)
        test_buf[i] = (uint8_t)(0xF0 + i);
    for (i = 0; i < TEST_BUF_BYTES; i++)
        test_buf[TEST_BUF_OFFS + i] = (uint8_t)i;

    data_cache_hit_writeback(test_buf, TEST_BUF_SIZE);
    data_cache_hit_invalidate(test_buf, TEST_BUF_SIZE);
    compute_expected(&expected);

    fn = be_cart_entry();
    fn(UncachedAddr(test_buf + TEST_BUF_OFFS), UncachedAddr(&res));
    data_cache_hit_invalidate(&res, BE_LOAD_RESULT_CACHE_BYTES);
    data_cache_hit_invalidate(test_buf, TEST_BUF_OFFS);

    display_init(RESOLUTION_640x480, DEPTH_16_BPP, 1, GAMMA_NONE, ANTIALIAS_RESAMPLE);
    joypad_init();
    wait_ms(100);

    draw_results((const be_load_result_t *)UncachedAddr(&res), (void *)fn);

    for (;;)
        wait_ms(1000);

    return 0;
}
