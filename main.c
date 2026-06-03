#include <libdragon.h>
#include <stdint.h>
#include <stdio.h>

#include "be_cart.h"

#define LINE_H 14

static uint8_t test_buf[16] __attribute__((aligned(16)));

static be_ldl_ldr_fn be_cart_entry(void)
{
    phys_addr_t phys = BE_CART_PHYS_BASE + BE_CART_ROM_OFFSET;
    return (be_ldl_ldr_fn)VirtualUncachedAddr(phys);
}

static uint32_t cp0_config_be(void)
{
    uint32_t cfg;

    __asm__ volatile("mfc0 %0, $16" : "=r"(cfg));
    return (cfg >> 15) & 1u;
}

static uint32_t cp0_status_re(void)
{
    uint32_t sr;

    __asm__ volatile("mfc0 %0, $12" : "=r"(sr));
    return (sr >> CP0_STATUS_RE_BIT) & 1u;
}

static void draw_line(surface_t *disp, int x, int *y, const char *buf)
{
    graphics_draw_text(disp, x, *y, buf);
    *y += LINE_H;
}

static void draw_reg64(surface_t *disp, int x, int *y, const char *label, uint64_t v)
{
    char buf[80];

    snprintf(buf, sizeof(buf), "%s %08X %08X",
        label, (unsigned)(v >> 32), (unsigned)v);
    draw_line(disp, x, y, buf);
}

static void draw_results(const be_ldl_ldr_result_t *res,
    phys_addr_t cart_phys, void *cart_fn)
{
    surface_t *disp;
    char buf[80];
    int x = 8;
    int y = 8;
    uint32_t bg = graphics_make_color(0x18, 0x18, 0x28, 0xFF);
    uint32_t fg = graphics_make_color(0xE0, 0xE0, 0xE0, 0xFF);

    disp = display_get();
    if (!disp)
        return;

    graphics_draw_box(disp, 0, 0, display_get_width(), display_get_height(), bg);
    graphics_set_color(fg, bg);

    draw_line(disp, x, &y, "BE/RE LDL/LDR (4 tests)");
    snprintf(buf, sizeof(buf), "cart phys %08X", (unsigned)cart_phys);
    draw_line(disp, x, &y, buf);
    snprintf(buf, sizeof(buf), "cart fn  %08X", (unsigned)(uintptr_t)cart_fn);
    draw_line(disp, x, &y, buf);

    snprintf(buf, sizeof(buf),
        "RAM: %02X %02X %02X %02X %02X %02X %02X %02X",
        (unsigned)test_buf[0], (unsigned)test_buf[1],
        (unsigned)test_buf[2], (unsigned)test_buf[3],
        (unsigned)test_buf[4], (unsigned)test_buf[5],
        (unsigned)test_buf[6], (unsigned)test_buf[7]);
    draw_line(disp, x, &y, buf);
    snprintf(buf, sizeof(buf),
        "     %02X %02X %02X %02X %02X %02X %02X %02X",
        (unsigned)test_buf[8], (unsigned)test_buf[9],
        (unsigned)test_buf[10], (unsigned)test_buf[11],
        (unsigned)test_buf[12], (unsigned)test_buf[13],
        (unsigned)test_buf[14], (unsigned)test_buf[15]);
    draw_line(disp, x, &y, buf);

    snprintf(buf, sizeof(buf), "cfg0 BE=%u clr BE=%u set BE=%u",
        (unsigned)((res->cfg0 >> 15) & 1u),
        (unsigned)((res->cfg_after_clear >> 15) & 1u),
        (unsigned)((res->cfg_after_set >> 15) & 1u));
    draw_line(disp, x, &y, buf);

    snprintf(buf, sizeof(buf), "Status RE=%u (during RE tests)",
        (unsigned)((res->status_with_re >> CP0_STATUS_RE_BIT) & 1u));
    draw_line(disp, x, &y, buf);

    if (res->err != 0) {
        snprintf(buf, sizeof(buf), "FAIL err=%u", (unsigned)res->err);
        draw_line(disp, x, &y, buf);
    } else {
        draw_reg64(disp, x, &y, "BE0 RE0", res->reg_be0);
        draw_reg64(disp, x, &y, "BE0 RE1", res->reg_be0_re);
        draw_reg64(disp, x, &y, "BE1 RE0", res->reg_be1);
        draw_reg64(disp, x, &y, "BE1 RE1", res->reg_be1_re);
    }

    snprintf(buf, sizeof(buf), "cfgBE readback %u RE readback %u",
        (unsigned)cp0_config_be(), (unsigned)cp0_status_re());
    draw_line(disp, x, &y, buf);

    display_show(disp);
}

int main(void)
{
    static be_ldl_ldr_result_t res __attribute__((aligned(16)));
    be_ldl_ldr_fn fn;
    phys_addr_t cart_phys = BE_CART_PHYS_BASE + BE_CART_ROM_OFFSET;
    int i;

    timer_init();

    for (i = 0; i < 16; i++)
        test_buf[i] = (uint8_t)i;

    data_cache_hit_writeback(test_buf, 16);
    data_cache_hit_invalidate(test_buf, 16);

    fn = be_cart_entry();

    fn(UncachedAddr(test_buf), UncachedAddr(&res));
    data_cache_hit_invalidate(&res, BE_LDL_LDR_RESULT_CACHE_BYTES);

    rdpq_init();
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 1, GAMMA_NONE, ANTIALIAS_RESAMPLE);
    joypad_init();
    wait_ms(100);

    draw_results(&res, cart_phys, (void *)fn);

    for (;;)
        wait_ms(1000);

    return 0;
}
