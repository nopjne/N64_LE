#include <libdragon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "be_cart.h"
#include "be_cart_offsets.h"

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

typedef struct {
    uint32_t lh_be0[BE_LH_OFFS];
    uint32_t lh_be1[BE_LH_OFFS];
    uint32_t lw_be0[BE_LW_OFFS];
    uint32_t lw_be1[BE_LW_OFFS];
    uint64_t ld_be0;
    uint64_t ld_be1;
    be_ldl_lb_result_t ldl_lb[BE_BUF_ALIGN_COUNT];
    uint8_t sb_cached[TEST_BUF_BYTES];
    uint8_t sb_uncached[SB_UNC_REGION_BYTES];
} be_expected_t;

static const be_expected_t expected = {
    .lh_be0 = { 0x0100, 0x0302, 0x0504, 0x0706 },
    .lh_be1 = { 0x0302, 0x0100, 0x0706, 0x0504 },
    .lw_be0 = { 0x03020100, 0x07060504 },
    .lw_be1 = { 0x03020100, 0x07060504 },
    .ld_be0 = 0x0001020304050607ull,
    .ld_be1 = 0x0302010007060504ull,
    .ldl_lb = {
        [0] = {
            .ldl_ldr_be0 = 0x0706050403020100ull,
            .ldl_ldr_be1 = 0x0400000000000003ull,
            .lb_be0 = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 },
            .lb_be1 = { 0x03, 0x02, 0x01, 0x00, 0x07, 0x06, 0x05, 0x04 },
        },
        [1] = {
            .ldl_ldr_be0 = 0x0807060504030201ull,
            .ldl_ldr_be1 = 0x0B0A09080F0E0302ull,
            .lb_be0 = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 },
            .lb_be1 = { 0x02, 0x01, 0x00, 0x07, 0x06, 0x05, 0x04, 0x0B },
        },
        [2] = {
            .ldl_ldr_be0 = 0x0908070605040302ull,
            .ldl_ldr_be1 = 0x0A09080F0E030201ull,
            .lb_be0 = { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09 },
            .lb_be1 = { 0x01, 0x00, 0x07, 0x06, 0x05, 0x04, 0x0B, 0x0A },
        },
        [3] = {
            .ldl_ldr_be0 = 0x0A09080706050403ull,
            .ldl_ldr_be1 = 0x09080F0E03020100ull,
            .lb_be0 = { 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A },
            .lb_be1 = { 0x00, 0x07, 0x06, 0x05, 0x04, 0x0B, 0x0A, 0x09 },
        },
        [4] = {
            .ldl_ldr_be0 = 0x0B0A090807060504ull,
            .ldl_ldr_be1 = 0x080F0E0302010007ull,
            .lb_be0 = { 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B },
            .lb_be1 = { 0x07, 0x06, 0x05, 0x04, 0x0B, 0x0A, 0x09, 0x08 },
        },
        [5] = {
            .ldl_ldr_be0 = 0x0C0B0A0908070605ull,
            .ldl_ldr_be1 = 0x0F0E030201000706ull,
            .lb_be0 = { 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C },
            .lb_be1 = { 0x06, 0x05, 0x04, 0x0B, 0x0A, 0x09, 0x08, 0x0F },
        },
        [6] = {
            .ldl_ldr_be0 = 0x0D0C0B0A09080706ull,
            .ldl_ldr_be1 = 0x0E03020100070605ull,
            .lb_be0 = { 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D },
            .lb_be1 = { 0x05, 0x04, 0x0B, 0x0A, 0x09, 0x08, 0x0F, 0x0E },
        },
        [7] = {
            .ldl_ldr_be0 = 0x0E0D0C0B0A090807ull,
            .ldl_ldr_be1 = 0x0302010007060504ull,
            .lb_be0 = { 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E },
            .lb_be1 = { 0x04, 0x0B, 0x0A, 0x09, 0x08, 0x0F, 0x0E, 0x0D },
        },
    },
    .sb_cached = {
        0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00,
        0x0F, 0x0E, 0x0D, 0xC8, 0x0B, 0x0A, 0x09, 0xC9,
    },
    .sb_uncached = {
        0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7,
        0xF8, 0xF9, 0xFA, 0xFB, 0x00, 0xFD, 0xFE, 0xFF,
    },
};

static be_load_test_fn be_cart_entry(void)
{
    phys_addr_t phys = BE_CART_PHYS_BASE + BE_CART_ROM_OFFSET;
    return (be_load_test_fn)VirtualUncachedAddr(phys);
}

static be_ldl_lb_test_fn be_ldl_lb_entry(void)
{
    uintptr_t base = (uintptr_t)VirtualUncachedAddr(
        BE_CART_PHYS_BASE + BE_CART_ROM_OFFSET);
    return (be_ldl_lb_test_fn)(base + BE_LDL_LB_TEST_OFF);
}

static uint32_t cp0_config_be(void)
{
    uint32_t cfg;

    __asm__ volatile("mfc0 %0, $16" : "=r"(cfg));
    return (cfg >> 15) & 1u;
}

#define CHAR_W 8

static uint32_t disp_bg;
static uint32_t disp_fg;
static uint32_t disp_ok;
static uint32_t disp_bad;

static void disp_init_colors(uint32_t bg, uint32_t fg, uint32_t ok, uint32_t bad)
{
    disp_bg = bg;
    disp_fg = fg;
    disp_ok = ok;
    disp_bad = bad;
    graphics_set_color(fg, bg);
}

static int text_px(const char *s)
{
    return (int)strlen(s) * CHAR_W;
}

static void draw_text_fg(surface_t *disp, int x, int y, const char *s, uint32_t fg)
{
    graphics_set_color(fg, disp_bg);
    graphics_draw_text(disp, x, y, s);
    graphics_set_color(disp_fg, disp_bg);
}

static void draw_token(surface_t *disp, int y, int *cx, const char *tok, int match)
{
    draw_text_fg(disp, *cx, y, tok, match ? disp_fg : disp_bad);
    *cx += text_px(tok);
}

static void draw_u32_token(surface_t *disp, int y, int *cx,
    uint32_t got, uint32_t want, const char *suffix)
{
    char t[16];

    snprintf(t, sizeof(t), "%08X%s", (unsigned)got, suffix);
    draw_token(disp, y, cx, t, got == want);
}

static void draw_byte_token(surface_t *disp, int y, int *cx, uint8_t got, uint8_t want)
{
    char t[8];

    snprintf(t, sizeof(t), "%02X ", (unsigned)got);
    draw_token(disp, y, cx, t, got == want);
}

static void draw_u16_token(surface_t *disp, int y, int *cx, uint16_t got, uint16_t want)
{
    char t[8];

    snprintf(t, sizeof(t), "%04X ", (unsigned)got);
    draw_token(disp, y, cx, t, got == want);
}

static void draw_check_line(surface_t *disp, int x, int *y,
    const char *exp_text, int pass)
{
    int cx = x;

    draw_text_fg(disp, cx, *y, "exp ", disp_fg);
    cx += text_px("exp ");
    draw_text_fg(disp, cx, *y, exp_text, disp_fg);
    cx += text_px(exp_text);
    draw_text_fg(disp, cx, *y, pass ? " PASS" : " FAIL",
        pass ? disp_ok : disp_bad);
    *y += LINE_H;
}

static void draw_hex_cmp_line(surface_t *disp, int x, int *y,
    const char *label, const uint8_t *got, const uint8_t *want, int n)
{
    int cx = x;
    int i;

    draw_text_fg(disp, cx, *y, label, disp_fg);
    cx += text_px(label);
    for (i = 0; i < n; i++)
        draw_byte_token(disp, *y, &cx, got[i], want[i]);
    *y += LINE_H;
}

static void buf_append_hex_byte(char *buf, size_t buf_size, uint8_t value)
{
    size_t len = strlen(buf);
    if (len + 4 >= buf_size)
        return;
    snprintf(buf + len, buf_size - len, "%02X ", (unsigned)value);
}

static void buf_append_hex16(char *buf, size_t buf_size, uint16_t value)
{
    size_t len = strlen(buf);
    if (len + 6 >= buf_size)
        return;
    snprintf(buf + len, buf_size - len, "%04X ", (unsigned)value);
}

static void draw_hex_check(surface_t *disp, int x, int *y,
    const char *label, const uint8_t *got, const uint8_t *want, int n)
{
    int i;
    int pass = 1;

    draw_hex_cmp_line(disp, x, y, label, got, want, n);

    draw_exp_buf[0] = '\0';
    for (i = 0; i < n; i++) {
        if (got[i] != want[i])
            pass = 0;
        buf_append_hex_byte(draw_exp_buf, sizeof(draw_exp_buf), want[i]);
    }
    draw_check_line(disp, x, y, draw_exp_buf, pass);
}

static void draw_ldl_lb_results(surface_t *disp, int x, int *y,
    const be_ldl_lb_result_t *got, const be_expected_t *exp)
{
    int off;
    int i;
    int pass;

    for (off = 0; off < BE_BUF_ALIGN_COUNT; off++) {
        int cx;
        uint32_t g0h, g0l, g1h, g1l;
        uint32_t w0h, w0l, w1h, w1l;

        if (*y > 456)
            break;

        g0h = (uint32_t)(got[off].ldl_ldr_be0 >> 32);
        g0l = (uint32_t)got[off].ldl_ldr_be0;
        g1h = (uint32_t)(got[off].ldl_ldr_be1 >> 32);
        g1l = (uint32_t)got[off].ldl_ldr_be1;
        w0h = (uint32_t)(exp->ldl_lb[off].ldl_ldr_be0 >> 32);
        w0l = (uint32_t)exp->ldl_lb[off].ldl_ldr_be0;
        w1h = (uint32_t)(exp->ldl_lb[off].ldl_ldr_be1 >> 32);
        w1l = (uint32_t)exp->ldl_lb[off].ldl_ldr_be1;

        cx = x;
        snprintf(draw_line_buf, sizeof(draw_line_buf), "L+%u ", (unsigned)off);
        draw_text_fg(disp, cx, *y, draw_line_buf, disp_fg);
        cx += text_px(draw_line_buf);
        draw_u32_token(disp, *y, &cx, g0h, w0h, "");
        draw_u32_token(disp, *y, &cx, g0l, w0l, " ");
        draw_u32_token(disp, *y, &cx, g1h, w1h, "");
        draw_u32_token(disp, *y, &cx, g1l, w1l, "");
        *y += LINE_H;

        if (off == 0) {
            pass = got[off].ldl_ldr_be0 == exp->ldl_lb[off].ldl_ldr_be0
                && got[off].ldl_ldr_be1 == exp->ldl_lb[off].ldl_ldr_be1;
            snprintf(draw_exp_buf, sizeof(draw_exp_buf),
                "%08X%08X %08X%08X",
                (unsigned)w0h, (unsigned)w0l,
                (unsigned)w1h, (unsigned)w1l);
            draw_check_line(disp, x, y, draw_exp_buf, pass);
        }
    }

    for (off = 0; off < BE_BUF_ALIGN_COUNT; off++) {
        int cx;

        if (*y > 456)
            break;

        pass = 1;
        cx = x;
        snprintf(draw_line_buf, sizeof(draw_line_buf), "B+%u LE ", (unsigned)off);
        draw_text_fg(disp, cx, *y, draw_line_buf, disp_fg);
        cx += text_px(draw_line_buf);
        for (i = 0; i < 8; i++) {
            uint8_t g0 = (uint8_t)(got[off].lb_be0[i] & 0xFFu);
            uint8_t w0 = (uint8_t)(exp->ldl_lb[off].lb_be0[i] & 0xFFu);
            uint8_t g1 = (uint8_t)(got[off].lb_be1[i] & 0xFFu);
            uint8_t w1 = (uint8_t)(exp->ldl_lb[off].lb_be1[i] & 0xFFu);

            if (g0 != w0 || g1 != w1)
                pass = 0;
            draw_byte_token(disp, *y, &cx, g0, w0);
        }
        draw_text_fg(disp, cx, *y, "BE ", disp_fg);
        cx += text_px("BE ");
        for (i = 0; i < 8; i++) {
            uint8_t g1 = (uint8_t)(got[off].lb_be1[i] & 0xFFu);
            uint8_t w1 = (uint8_t)(exp->ldl_lb[off].lb_be1[i] & 0xFFu);

            draw_byte_token(disp, *y, &cx, g1, w1);
        }
        *y += LINE_H;

        draw_exp_buf[0] = '\0';
        strncat(draw_exp_buf, "LE ", sizeof(draw_exp_buf) - 1);
        for (i = 0; i < 8; i++)
            buf_append_hex_byte(draw_exp_buf, sizeof(draw_exp_buf),
                (uint8_t)(exp->ldl_lb[off].lb_be0[i] & 0xFFu));
        strncat(draw_exp_buf, "BE ", sizeof(draw_exp_buf) - strlen(draw_exp_buf) - 1);
        for (i = 0; i < 8; i++)
            buf_append_hex_byte(draw_exp_buf, sizeof(draw_exp_buf),
                (uint8_t)(exp->ldl_lb[off].lb_be1[i] & 0xFFu));
        draw_check_line(disp, x, y, draw_exp_buf, pass);
    }
}

static void draw_lh_results(surface_t *disp, int x, int *y,
    const be_load_result_t *res, const be_expected_t *exp)
{
    int i;
    int pass = 1;
    int cx;

    cx = x;
    draw_text_fg(disp, cx, *y, "LH  LE ", disp_fg);
    cx += text_px("LH  LE ");
    for (i = 0; i < 4; i++) {
        uint16_t g0 = (uint16_t)(res->lh_be0[i] & 0xFFFFu);
        uint16_t w0 = (uint16_t)(exp->lh_be0[i] & 0xFFFFu);
        uint16_t g1 = (uint16_t)(res->lh_be1[i] & 0xFFFFu);
        uint16_t w1 = (uint16_t)(exp->lh_be1[i] & 0xFFFFu);

        if (g0 != w0 || g1 != w1)
            pass = 0;
        draw_u16_token(disp, *y, &cx, g0, w0);
    }
    draw_text_fg(disp, cx, *y, "BE ", disp_fg);
    cx += text_px("BE ");
    for (i = 0; i < 4; i++) {
        uint16_t g1 = (uint16_t)(res->lh_be1[i] & 0xFFFFu);
        uint16_t w1 = (uint16_t)(exp->lh_be1[i] & 0xFFFFu);

        draw_u16_token(disp, *y, &cx, g1, w1);
    }
    *y += LINE_H;

    draw_exp_buf[0] = '\0';
    strncat(draw_exp_buf, "LE ", sizeof(draw_exp_buf) - 1);
    for (i = 0; i < 4; i++)
        buf_append_hex16(draw_exp_buf, sizeof(draw_exp_buf),
            (uint16_t)(exp->lh_be0[i] & 0xFFFFu));
    strncat(draw_exp_buf, "BE ", sizeof(draw_exp_buf) - strlen(draw_exp_buf) - 1);
    for (i = 0; i < 4; i++)
        buf_append_hex16(draw_exp_buf, sizeof(draw_exp_buf),
            (uint16_t)(exp->lh_be1[i] & 0xFFFFu));
    draw_check_line(disp, x, y, draw_exp_buf, pass);
}

static void draw_sb_results(surface_t *disp, int x, int *y)
{
    draw_hex_check(disp, x, y, "SB0C",
        test_buf + TEST_BUF_OFFS, expected.sb_cached, TEST_BUF_BYTES);

    draw_hex_check(disp, x, y, "SB0U",
        test_buf + SB_UNC_REGION_OFFS, expected.sb_uncached,
        SB_UNC_REGION_BYTES);
}

static void draw_results(const be_load_result_t *res,
    const be_ldl_lb_result_t *ldl_lb, void *cart_fn)
{
    surface_t *disp;
    int x = 8;
    int y = 8;
    int pass;
    int cx;
    uint32_t bg = graphics_make_color(0x18, 0x18, 0x28, 0xFF);
    uint32_t fg = graphics_make_color(0xE0, 0xE0, 0xE0, 0xFF);
    uint32_t ok = graphics_make_color(0x40, 0xD0, 0x60, 0xFF);
    uint32_t bad = graphics_make_color(0xF0, 0x50, 0x50, 0xFF);

    disp = display_get();
    if (!disp)
        return;

    graphics_draw_box(disp, 0, 0, display_get_width(), display_get_height(), bg);
    graphics_set_default_font();
    disp_init_colors(bg, fg, ok, bad);

    pass = res->err == 0;
    cx = x;
    snprintf(draw_line_buf, sizeof(draw_line_buf),
        "BE tests (no RE) fn %08X err=%u ",
        (unsigned)(uintptr_t)cart_fn, (unsigned)res->err);
    draw_text_fg(disp, cx, y, draw_line_buf, disp_fg);
    cx += text_px(draw_line_buf);
    draw_text_fg(disp, cx, y, pass ? "PASS" : "FAIL", pass ? disp_ok : disp_bad);
    y += LINE_H;

    draw_ldl_lb_results(disp, x, &y, ldl_lb, &expected);
    draw_lh_results(disp, x, &y, res, &expected);

    pass = res->lw_be0[0] == expected.lw_be0[0]
        && res->lw_be0[1] == expected.lw_be0[1]
        && res->lw_be1[0] == expected.lw_be1[0]
        && res->lw_be1[1] == expected.lw_be1[1];
    cx = x;
    draw_text_fg(disp, cx, y, "LW0 ", disp_fg);
    cx += text_px("LW0 ");
    draw_u32_token(disp, y, &cx, res->lw_be0[0], expected.lw_be0[0], " ");
    draw_u32_token(disp, y, &cx, res->lw_be0[1], expected.lw_be0[1], " ");
    draw_text_fg(disp, cx, y, "LW1 ", disp_fg);
    cx += text_px("LW1 ");
    draw_u32_token(disp, y, &cx, res->lw_be1[0], expected.lw_be1[0], " ");
    draw_u32_token(disp, y, &cx, res->lw_be1[1], expected.lw_be1[1], " ");
    y += LINE_H;
    snprintf(draw_exp_buf, sizeof(draw_exp_buf),
        "%08X %08X LW1 %08X %08X",
        (unsigned)expected.lw_be0[0], (unsigned)expected.lw_be0[1],
        (unsigned)expected.lw_be1[0], (unsigned)expected.lw_be1[1]);
    draw_check_line(disp, x, &y, draw_exp_buf, pass);

    pass = res->ld_be0 == expected.ld_be0 && res->ld_be1 == expected.ld_be1;
    cx = x;
    draw_text_fg(disp, cx, y, "LD0 ", disp_fg);
    cx += text_px("LD0 ");
    draw_u32_token(disp, y, &cx, (uint32_t)(res->ld_be0 >> 32),
        (uint32_t)(expected.ld_be0 >> 32), "");
    draw_u32_token(disp, y, &cx, (uint32_t)res->ld_be0,
        (uint32_t)expected.ld_be0, " ");
    draw_text_fg(disp, cx, y, "LD1 ", disp_fg);
    cx += text_px("LD1 ");
    draw_u32_token(disp, y, &cx, (uint32_t)(res->ld_be1 >> 32),
        (uint32_t)(expected.ld_be1 >> 32), "");
    draw_u32_token(disp, y, &cx, (uint32_t)res->ld_be1,
        (uint32_t)expected.ld_be1, "");
    y += LINE_H;
    snprintf(draw_exp_buf, sizeof(draw_exp_buf), "%08X%08X LD1 %08X%08X",
        (unsigned)(expected.ld_be0 >> 32), (unsigned)expected.ld_be0,
        (unsigned)(expected.ld_be1 >> 32), (unsigned)expected.ld_be1);
    draw_check_line(disp, x, &y, draw_exp_buf, pass);

    {
        uint32_t be0_got = (res->cfg_after_clear >> 15) & 1u;
        uint32_t be1_got = (res->cfg_after_set >> 15) & 1u;
        uint32_t rb_got = cp0_config_be();
        uint32_t rb_exp = (res->cfg0 >> 15) & 1u;
        char t[8];

        pass = be0_got == 0u && be1_got == 1u && rb_got == rb_exp;
        cx = x;
        draw_text_fg(disp, cx, y, "cfg BE0=", disp_fg);
        cx += text_px("cfg BE0=");
        snprintf(t, sizeof(t), "%u", (unsigned)be0_got);
        draw_token(disp, y, &cx, t, be0_got == 0u);
        draw_text_fg(disp, cx, y, " BE1=", disp_fg);
        cx += text_px(" BE1=");
        snprintf(t, sizeof(t), "%u", (unsigned)be1_got);
        draw_token(disp, y, &cx, t, be1_got == 1u);
        draw_text_fg(disp, cx, y, " rb=", disp_fg);
        cx += text_px(" rb=");
        snprintf(t, sizeof(t), "%u", (unsigned)rb_got);
        draw_token(disp, y, &cx, t, rb_got == rb_exp);
        y += LINE_H;
        snprintf(draw_exp_buf, sizeof(draw_exp_buf), "BE0=0 BE1=1 rb=%u",
            (unsigned)rb_exp);
        draw_check_line(disp, x, &y, draw_exp_buf, pass);
    }

    draw_sb_results(disp, x, &y);

    if (disp->buffer)
        data_cache_hit_writeback(disp->buffer, disp->stride * disp->height);
    display_show(disp);
}

int main(void)
{
    static be_load_result_t res __attribute__((aligned(16)));
    static be_ldl_lb_result_t ldl_lb[BE_BUF_ALIGN_COUNT]
        __attribute__((aligned(16)));
    be_load_test_fn fn;
    be_ldl_lb_test_fn ldl_lb_fn;
    int i;

    timer_init();

    for (i = 0; i < TEST_BUF_OFFS; i++)
        test_buf[i] = (uint8_t)(0xF0 + i);
    //for (i = 0; i < TEST_BUF_BYTES; i++)
    //    test_buf[TEST_BUF_OFFS + i] = (uint8_t)i;

    i = 0;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x03;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x02;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x01;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x00;

    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x07;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x06;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x05;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x04;

    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x0B;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x0A;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x09;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x08;

    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x0F;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x0E;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x0D;
    test_buf[TEST_BUF_OFFS + i++] = (uint8_t)0x0C;

    data_cache_hit_writeback(test_buf, TEST_BUF_SIZE);
    data_cache_hit_invalidate(test_buf, TEST_BUF_SIZE);

    ldl_lb_fn = be_ldl_lb_entry();
    for (i = 0; i < BE_BUF_ALIGN_COUNT; i++) {
        ldl_lb_fn(UncachedAddr(test_buf + TEST_BUF_OFFS + i),
            UncachedAddr(&ldl_lb[i]));
        data_cache_hit_invalidate(&ldl_lb[i], BE_LDL_LB_RESULT_CACHE_BYTES);
    }

    fn = be_cart_entry();
    fn(UncachedAddr(test_buf + TEST_BUF_OFFS), UncachedAddr(&res));
    data_cache_hit_invalidate(&res, BE_LOAD_RESULT_CACHE_BYTES);
    data_cache_hit_invalidate(test_buf, TEST_BUF_OFFS);

    display_init(RESOLUTION_640x480, DEPTH_16_BPP, 1, GAMMA_NONE, ANTIALIAS_RESAMPLE);
    joypad_init();
    wait_ms(100);

    draw_results((const be_load_result_t *)UncachedAddr(&res),
        (const be_ldl_lb_result_t *)ldl_lb, (void *)fn);

    for (;;)
        wait_ms(1000);

    return 0;
}
