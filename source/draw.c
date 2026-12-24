#include "draw.h"
#include "menu.h"
#include "font8x8.h"
#include "plugin_common.h"
#include <orbis/VideoOut.h>

#define FMT_RGBA8 0x80000000u

/* registered buffers (captured in the sceVideoOutRegisterBuffers hook) */
static void *s_bufs[8];
static int s_nbufs;
static int32_t s_vo = -1;
static int s_fmt;            /* FMT_RGBA8 or A8B8G8R8 */
static uint32_t s_w, s_h;
static int s_valid;

int draw_available(void)
{
    return s_valid;
}

int draw_on_register(void * const *bufs, int32_t n,
                     const OrbisVideoOutBufferAttribute *attr, int32_t vo)
{
    s_valid = 0;
    s_nbufs = 0;
    s_vo = vo;
    if (!attr || !bufs || n <= 0 || n > 8)
        return 0;
    if (attr->tmode != ORBIS_VIDEO_OUT_TILING_MODE_LINEAR)
        return 0;
    if (attr->format == (int32_t)FMT_RGBA8)
        s_fmt = FMT_RGBA8;
    else if (attr->format == (int32_t)ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB)
        s_fmt = ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB;
    else
        return 0;
    s_w = attr->width;
    s_h = attr->height;
    if (s_w < 64 || s_h < 64 || s_w > 7680 || s_h > 4320)
        return 0;

    for (int32_t i = 0; i < n && i < 8; i++) {
        if (!bufs[i])
            break;
        s_bufs[s_nbufs++] = bufs[i];
    }
    s_valid = s_nbufs > 0;
    final_printf("overlay: %dx%d fmt=0x%x buffers=%d pitch=%u\n",
                 s_w, s_h, s_fmt, s_nbufs, (unsigned)attr->pixelPitch);
    return s_valid;
}

/* ------------------------------------------------------------------ */
/* pixel output - colors are canonical 0xAARRGGBB, converted per fmt   */
/* ------------------------------------------------------------------ */
static void put_px(uint8_t *base, uint32_t x, uint32_t y, uint32_t rgba)
{
    if (x >= s_w || y >= s_h)
        return;
    uint8_t a = (uint8_t)(rgba >> 24);
    uint8_t r = (uint8_t)(rgba >> 16);
    uint8_t g = (uint8_t)(rgba >> 8);
    uint8_t b = (uint8_t)rgba;
    uint32_t c;
    if (s_fmt == FMT_RGBA8)
        c = ((uint32_t)a << 24) | ((uint32_t)b << 16) | ((uint32_t)g << 8) | r;
    else /* A8B8G8R8: bytes A,B,G,R little endian */
        c = ((uint32_t)r << 24) | ((uint32_t)g << 16) | ((uint32_t)b << 8) | a;
    uint32_t off = (y * s_w + x) * 4;
    memcpy(base + off, &c, 4);
}

static void fill_rect(uint8_t *base, uint32_t x, uint32_t y,
                      uint32_t w, uint32_t h, uint32_t rgba)
{
    if (x >= s_w || y >= s_h)
        return;
    if (x + w > s_w) w = s_w - x;
    if (y + h > s_h) h = s_h - y;
    for (uint32_t j = 0; j < h; j++)
        for (uint32_t i = 0; i < w; i++)
            put_px(base, x + i, y + j, rgba);
}

static void draw_char(uint8_t *base, uint32_t x, uint32_t y, char ch,
                      uint32_t rgba, uint32_t scale)
{
    if (ch < 32 || ch > 126)
        return;
    const uint8_t *glyph = font8x8[ch - 32];
    for (uint32_t row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        if (!bits)
            continue;
        for (uint32_t col = 0; col < 8; col++) {
            if (!(bits & (1u << col)))
                continue;
            for (uint32_t sy = 0; sy < scale; sy++)
                for (uint32_t sx = 0; sx < scale; sx++)
                    put_px(base, x + col * scale + sx, y + row * scale + sy, rgba);
        }
    }
}

static void draw_text(uint8_t *base, uint32_t x, uint32_t y, const char *s,
                      uint32_t rgba, uint32_t scale)
{
    uint32_t cx = x;
    for (; *s; s++) {
        if (*s == '\n') {
            y += 8 * scale + 2;
            cx = x;
            continue;
        }
        draw_char(base, cx, y, *s, rgba, scale);
        cx += 8 * scale;
    }
}

#define C_BG     0xC0101010u
#define C_BORDER 0xFF40C0FFu
#define C_TEXT   0xFFFFFFFFu
#define C_SEL_BG 0x803080FFu
#define C_TITLE  0xFF40E0FFu
#define C_DIM    0xFF909090u
#define C_OK     0xFF40FF40u

static uint32_t panel_scale(void)
{
    return (s_h <= 768) ? 2 : 3;
}

static void draw_frame(uint8_t *base, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h)
{
    fill_rect(base, x0, y0, w, h, C_BG);
    fill_rect(base, x0, y0, w, 2, C_BORDER);
    fill_rect(base, x0, y0 + h - 2, w, 2, C_BORDER);
    fill_rect(base, x0, y0, 2, h, C_BORDER);
    fill_rect(base, x0 + w - 2, y0, 2, h, C_BORDER);
}

static int draw_menu_into(void *user_buf)
{
    if (!s_valid || !user_buf)
        return 0;
    uint32_t sc = panel_scale();
    uint8_t *base = (uint8_t *)user_buf;
    const uint32_t cw = 8 * sc;
    const uint32_t rowh = cw + 4;
    const uint32_t pad = 12;
    const uint32_t boxw = 24 * cw + 4 * pad;
    const uint32_t boxh = pad * 2 + rowh * (MENU_COUNT + 2);

    uint32_t x0 = (s_w > boxw + 32) ? (s_w - boxw - 24) : 8;
    uint32_t y0 = 24;
    draw_frame(base, x0, y0, boxw, boxh);

    uint32_t ty = y0 + pad;
    draw_text(base, x0 + pad, ty, "CUPHEAD MOD", C_TITLE, sc);
    ty += rowh;

    for (int i = 0; i < MENU_COUNT; i++) {
        char line[48];
        if (i == menu_get_sel())
            fill_rect(base, x0 + 4, ty - 2, boxw - 8, rowh, C_SEL_BG);
        if (i == MENU_HEARTS)
            snprintf(line, sizeof(line), "VIDAS: %d", menu_get_hearts());
        else if (i == MENU_WEAPON)
            snprintf(line, sizeof(line), "ARMA: %s",
                         game_weapon_name(menu_get_weapon_idx()));
        else
            snprintf(line, sizeof(line), "%s", menu_item_label(i));
        draw_text(base, x0 + pad, ty, line, C_TEXT, sc);
        ty += rowh;
    }
    draw_text(base, x0 + pad, ty + 4, "X ativa  L3+R3 fecha", C_DIM, sc > 2 ? 2 : 1);
    return 1;
}

static int draw_status_into(void *user_buf, const game_status_t *st)
{
    if (!s_valid || !user_buf)
        return 0;
    uint32_t sc = panel_scale();
    uint8_t *base = (uint8_t *)user_buf;
    const uint32_t cw = 8 * sc;
    const uint32_t rowh = cw + 4;
    const uint32_t pad = 12;
    const uint32_t boxw = 34 * cw + 2 * pad;
    const uint32_t boxh = pad * 2 + rowh * 9;
    char line[64];

    uint32_t x0 = 24;
    uint32_t y0 = 24;
    draw_frame(base, x0, y0, boxw, boxh);

    uint32_t ty = y0 + pad;
    draw_text(base, x0 + pad, ty, "STATUS CUPHEAD", C_TITLE, sc);
    ty += rowh;

    snprintf(line, sizeof(line), "VERSAO: %s", st->version[0] ? st->version : "?");
    draw_text(base, x0 + pad, ty, line, C_TEXT, sc); ty += rowh;

    snprintf(line, sizeof(line), "CAVE: %s", st->cave_ok ? "OK" : "OFF");
    draw_text(base, x0 + pad, ty, line, st->cave_ok ? C_OK : C_DIM, sc); ty += rowh;

    snprintf(line, sizeof(line), "HP site: %s  Sup: %s  (var %d/%d)",
                 st->hp_site_ok ? "OK" : "OFF", st->super_site_ok ? "OK" : "OFF",
                 st->hp_var, st->sup_var);
    draw_text(base, x0 + pad, ty, line, C_TEXT, sc); ty += rowh;

    snprintf(line, sizeof(line), "Objeto: %s  Ouro: %s",
                 st->obj_valid ? "VALIDO" : "NAO", st->gold_ok ? "OK" : "OFF");
    draw_text(base, x0 + pad, ty, line, C_TEXT, sc); ty += rowh;

    snprintf(line, sizeof(line), "Loadout: %s", st->loadout_found ? "OK" : "NAO");
    draw_text(base, x0 + pad, ty, line, st->loadout_found ? C_OK : C_DIM, sc); ty += rowh;

    snprintf(line, sizeof(line), "Arma: %s (raw 0x%X)",
                 st->weapon_idx >= 0 ? game_weapon_name(st->weapon_idx) : "?",
                 (unsigned)st->weapon_raw);
    draw_text(base, x0 + pad, ty, line, C_TEXT, sc); ty += rowh;

    snprintf(line, sizeof(line), "Modo: %s",
                 st->weapon_mode == 1 ? "hash" : (st->weapon_mode == 0 ? "indice" : "?"));
    draw_text(base, x0 + pad, ty, line, C_DIM, sc); ty += rowh;

    draw_text(base, x0 + pad, ty, "X fecha o status", C_DIM, sc > 2 ? 2 : 1);
    return 1;
}

/* called from the sceVideoOutSubmitFlip hook */
void draw_on_submit(int32_t vo, int32_t buf_idx)
{
    if (!s_valid)
        return;
    if (s_vo >= 0 && vo != s_vo)
        return;
    if (buf_idx < 0 || buf_idx >= s_nbufs || !s_bufs[buf_idx])
        return;
    if (!menu_is_open())
        return;
    if (menu_status_open()) {
        game_status_t st;
        game_get_status(&st);
        draw_status_into(s_bufs[buf_idx], &st);
    } else {
        draw_menu_into(s_bufs[buf_idx]);
    }
}
