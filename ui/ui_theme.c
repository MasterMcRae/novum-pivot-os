#include "ui_theme.h"
#include "ui_i18n.h"
#include <string.h>

/* ---- fonts: generated Noto Sans SC subsets, Montserrat fallback for symbols ---- */
extern const lv_font_t np_font_12, np_font_14, np_font_16, np_font_20, np_font_24, np_font_28;
lv_font_t npf_12, npf_14, npf_16, npf_20, npf_24, npf_28;
static bool s_fonts;

void np_fonts_init(void)
{
    if (s_fonts) return;
    npf_12 = np_font_12; npf_12.fallback = &lv_font_montserrat_12;
    npf_14 = np_font_14; npf_14.fallback = &lv_font_montserrat_14;
    npf_16 = np_font_16; npf_16.fallback = &lv_font_montserrat_16;
    npf_20 = np_font_20; npf_20.fallback = &lv_font_montserrat_20;
    npf_24 = np_font_24; npf_24.fallback = &lv_font_montserrat_24;
    npf_28 = np_font_28; npf_28.fallback = &lv_font_montserrat_28;
    s_fonts = true;
}

/* ---------------- palettes ---------------- */
/* the dark palette is live from the first instruction: ui_init() may run before
 * any np_theme_set() call, and a zeroed palette draws an all-black screen. */
np_pal_t g_pal = {
    .bg = 0x0E1116, .panel = 0x151C24, .panel2 = 0x1C2632, .line = 0x263140,
    .t1 = 0xE6EDF3, .t2 = 0x9AA7B4, .t3 = 0x6B7785,
    .acc = 0x3FB6A8, .acc2 = 0x57D6C4, .ok = 0x4FD08A,
    .warn = 0xE0A458, .err = 0xE06868, .info = 0x5B8DEF,
    .on_acc = 0x052421,
};
bool     g_light;

static const np_pal_t DARK = {
    .bg = 0x0E1116, .panel = 0x151C24, .panel2 = 0x1C2632, .line = 0x263140,
    .t1 = 0xE6EDF3, .t2 = 0x9AA7B4, .t3 = 0x6B7785,
    .acc = 0x3FB6A8, .acc2 = 0x57D6C4, .ok = 0x4FD08A,
    .warn = 0xE0A458, .err = 0xE06868, .info = 0x5B8DEF,
    .on_acc = 0x052421,
};

static const np_pal_t LIGHT = {
    .bg = 0xF2F5F4, .panel = 0xFFFFFF, .panel2 = 0xE7EDEB, .line = 0xD9E2DF,
    .t1 = 0x121A1E, .t2 = 0x55636D, .t3 = 0x8A959B,
    .acc = 0x12907F, .acc2 = 0x34B3A2, .ok = 0x2E9E63,
    .warn = 0xB87A22, .err = 0xC24B4B, .info = 0x3B6FD4,
    .on_acc = 0xFFFFFF,
};

int np_icon_from_name(const char *name)
{
    static const struct { const char *n; int t; } M[] = {
        {"note", NP_ICON_NOTE}, {"calc", NP_ICON_CALC}, {"music", NP_ICON_MUSIC},
        {"game", NP_ICON_GAME}, {"weather", NP_ICON_WEATHER}, {"files", NP_ICON_FILES},
        {"device", NP_ICON_DEVICE}, {"camera", NP_ICON_CAMERA}, {"clock", NP_ICON_CLOCK},
        {"settings", NP_ICON_SETTINGS}, {"store", NP_ICON_STORE}, {"ai", NP_ICON_AI},
        {"timer", NP_ICON_TIMER}, {"about", NP_ICON_ABOUT}, {"todo", NP_ICON_TODO},
        {"calendar", NP_ICON_CALENDAR}, {"stopwatch", NP_ICON_STOPWATCH},
        {"convert", NP_ICON_CONVERT}, {"pomo", NP_ICON_POMO}, {"book", NP_ICON_BOOK},
        {"sketch", NP_ICON_SKETCH},
    };
    if (name)
        for (int i = 0; i < (int)(sizeof(M) / sizeof(M[0])); i++)
            if (!strcmp(name, M[i].n)) return M[i].t;
    return NP_ICON_AI;
}

void np_theme_set(bool light)
{
    g_light = light;
    g_pal = light ? LIGHT : DARK;
}

bool np_theme_is_light(void) { return g_light; }

/* ---------------- tiny builders ---------------- */
static void strip(lv_obj_t *o)
{
    lv_obj_remove_style_all(o);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);   /* containers must not swallow taps */
}

lv_obj_t *np_box(lv_obj_t *parent)
{
    lv_obj_t *o = lv_obj_create(parent);
    strip(o);
    lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
    return o;
}

lv_obj_t *np_card(lv_obj_t *parent)
{
    lv_obj_t *o = lv_obj_create(parent);
    strip(o);
    lv_obj_set_style_bg_color(o, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, 14, 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_border_color(o, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_style_pad_all(o, 12, 0);
    lv_obj_set_style_pad_row(o, 8, 0);
    if (g_light) {                     /* light theme gets a soft paper shadow */
        lv_obj_set_style_shadow_width(o, 14, 0);
        lv_obj_set_style_shadow_opa(o, 18, 0);
        lv_obj_set_style_shadow_color(o, lv_color_hex(0x0C2B26), 0);
        lv_obj_set_style_shadow_offset_y(o, 4, 0);
    }
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(o, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    return o;
}

lv_obj_t *np_label(lv_obj_t *parent, const char *txt, const lv_font_t *f, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, np_t(txt));
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

lv_obj_t *np_lbl_fill(lv_obj_t *parent, const char *txt, const lv_font_t *f, uint32_t color)
{
    lv_obj_t *l = np_label(parent, txt, f, color);
    lv_obj_set_width(l, lv_pct(100));
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_LEFT, 0);
    return l;
}

lv_obj_t *np_sect(lv_obj_t *parent, const char *txt)
{
    lv_obj_t *l = np_label(parent, txt, np_is_zh() ? NP_F_S : NP_F_XS, NP_C_T3);
    lv_obj_set_style_text_letter_space(l, np_is_zh() ? 0 : 1, 0);
    lv_obj_set_style_pad_top(l, 6, 0);
    return l;
}

void np_divider(lv_obj_t *parent)
{
    lv_obj_t *d = lv_obj_create(parent);
    strip(d);
    lv_obj_set_size(d, lv_pct(100), 1);
    lv_obj_set_style_bg_color(d, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
}

lv_obj_t *np_row(lv_obj_t *parent, const char *title, const char *sub, bool chevron)
{
    lv_obj_t *r = lv_obj_create(parent);
    strip(r);
    lv_obj_set_width(r, lv_pct(100));
    lv_obj_set_height(r, sub ? 54 : 45);
    lv_obj_set_style_bg_color(r, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(r, 12, 0);
    lv_obj_set_style_border_width(r, 1, 0);
    lv_obj_set_style_border_color(r, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_style_pad_hor(r, 12, 0);
    lv_obj_set_style_pad_ver(r, 6, 0);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *tl = np_label(r, title, NP_F_B, NP_C_T1);
    lv_obj_set_width(tl, lv_pct(100));
    lv_obj_set_style_text_align(tl, LV_TEXT_ALIGN_LEFT, 0);
    if (sub) {
        lv_obj_t *sl = np_label(r, sub, NP_F_XS, NP_C_T3);
        lv_obj_set_width(sl, lv_pct(100));
        lv_obj_set_style_text_align(sl, LV_TEXT_ALIGN_LEFT, 0);
    }

    if (chevron) {
        lv_obj_t *ch = np_label(r, LV_SYMBOL_RIGHT, NP_F_S, NP_C_T3);
        lv_obj_add_flag(ch, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(ch, LV_ALIGN_RIGHT_MID, 0, 0);
    }
    return r;
}

lv_obj_t *np_btn(lv_obj_t *parent, const char *txt, bool primary)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_height(b, NP_NAV_H);
    lv_obj_set_style_radius(b, 12, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    if (primary) {
        lv_obj_set_style_bg_color(b, lv_color_hex(NP_C_ACC), 0);
        lv_obj_set_style_text_color(b, lv_color_hex(NP_C_ON_ACC), 0);
    } else {
        lv_obj_set_style_bg_color(b, lv_color_hex(NP_C_PANEL), 0);
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_border_color(b, lv_color_hex(NP_C_LINE), 0);
        lv_obj_set_style_text_color(b, lv_color_hex(NP_C_T1), 0);
    }
    lv_obj_set_style_text_font(b, NP_F_B, 0);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, np_t(txt));
    lv_obj_center(l);
    return b;
}

lv_obj_t *np_pill(lv_obj_t *parent, const char *txt, uint32_t color)
{
    lv_obj_t *p = lv_obj_create(parent);
    strip(p);
    lv_obj_set_size(p, LV_SIZE_CONTENT, 20);
    lv_obj_set_style_bg_color(p, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_20, 0);
    lv_obj_set_style_radius(p, 6, 0);
    lv_obj_set_style_pad_hor(p, 7, 0);
    lv_obj_set_style_pad_ver(p, 1, 0);
    lv_obj_t *l = np_label(p, txt, NP_F_XS, color);
    lv_obj_center(l);
    return p;
}

lv_obj_t *np_switch(lv_obj_t *parent, bool on)
{
    lv_obj_t *s = lv_obj_create(parent);
    strip(s);
    lv_obj_set_size(s, 42, 24);
    lv_obj_set_style_radius(s, 12, 0);
    lv_obj_set_style_bg_color(s, lv_color_hex(on ? NP_C_ACC : NP_C_PANEL2), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s, 1, 0);
    lv_obj_set_style_border_color(s, lv_color_hex(NP_C_LINE), 0);
    lv_obj_t *k = lv_obj_create(s);
    strip(k);
    lv_obj_set_size(k, 18, 18);
    lv_obj_set_style_radius(k, 9, 0);
    lv_obj_set_style_bg_color(k, lv_color_hex(g_light ? 0xFFFFFF : NP_C_T1), 0);
    lv_obj_set_style_bg_opa(k, LV_OPA_COVER, 0);
    lv_obj_align(k, on ? LV_ALIGN_RIGHT_MID : LV_ALIGN_LEFT_MID, on ? -3 : 3, 0);
    return s;
}

/* ---------- drawn glyphs (no icon font) ---------- */
static lv_obj_t *bar(lv_obj_t *p, int x, int y, int w, int h, int r, uint32_t c, lv_opa_t op)
{
    lv_obj_t *o = lv_obj_create(p);
    strip(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(c), 0);
    lv_obj_set_style_bg_opa(o, op, 0);
    lv_obj_set_style_radius(o, r, 0);
    return o;
}

static lv_obj_t *ring(lv_obj_t *p, int x, int y, int d, int width, uint32_t c)
{
    lv_obj_t *o = lv_obj_create(p);
    strip(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, d, d);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(o, width, 0);
    lv_obj_set_style_border_color(o, lv_color_hex(c), 0);
    return o;
}

lv_obj_t *np_icon(lv_obj_t *parent, int type, int size)
{
    lv_obj_t *t = lv_obj_create(parent);
    strip(t);
    lv_obj_set_size(t, size, size);
    lv_obj_set_style_bg_color(t, lv_color_hex(NP_C_PANEL2), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(t, size / 3, 0);
    lv_obj_set_style_border_width(t, 1, 0);
    lv_obj_set_style_border_color(t, lv_color_hex(NP_C_LINE), 0);

    const int s = size;
    const uint32_t c = NP_C_ACC;
    const int u = s / 16;

    switch (type) {
    case NP_ICON_NOTE:
        bar(t, 4 * u, 4 * u, 8 * u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 4 * u, 7 * u, 8 * u, u, u / 2, c, LV_OPA_70);
        bar(t, 4 * u, 10 * u, 5 * u, u, u / 2, c, LV_OPA_50);
        break;
    case NP_ICON_CALC:
        bar(t, 4 * u, 3 * u, 8 * u, 2 * u, u / 2, c, LV_OPA_70);
        for (int r = 0; r < 2; r++)
            for (int k = 0; k < 3; k++)
                bar(t, (4 + k * 3) * u, (7 + r * 3) * u, 2 * u, 2 * u, u / 2, c, LV_OPA_COVER);
        break;
    case NP_ICON_MUSIC:
        ring(t, 3 * u, 9 * u, 4 * u, u, c);
        bar(t, 7 * u, 4 * u, u, 6 * u, u / 2, c, LV_OPA_70);
        bar(t, 7 * u, 4 * u, 4 * u, u, u / 2, c, LV_OPA_70);
        break;
    case NP_ICON_GAME:
        /* hand-held pad: rounded body, two grips, a d-pad and two buttons */
        bar(t, 2 * u, 5 * u, 12 * u, 6 * u, 2 * u, c, LV_OPA_60);
        bar(t, 2 * u, 9 * u, 3 * u, 3 * u, u, c, LV_OPA_60);
        bar(t, 11 * u, 9 * u, 3 * u, 3 * u, u, c, LV_OPA_60);
        bar(t, 4 * u, 7 * u, 3 * u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 5 * u, 6 * u, u, 3 * u, u / 2, c, LV_OPA_COVER);
        bar(t, 11 * u, 7 * u, u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 10 * u, 8 * u, u, u, u / 2, c, LV_OPA_COVER);
        break;
    case NP_ICON_WEATHER:
        ring(t, 4 * u, 5 * u, 7 * u, u, c);
        bar(t, 6 * u, 2 * u, u, u, u / 2, c, LV_OPA_50);
        bar(t, 2 * u, 8 * u, u, u, u / 2, c, LV_OPA_50);
        bar(t, 12 * u, 8 * u, u, u, u / 2, c, LV_OPA_50);
        break;
    case NP_ICON_FILES:
        bar(t, 3 * u, 5 * u, 4 * u, 2 * u, u / 2, c, LV_OPA_50);
        bar(t, 3 * u, 6 * u, 10 * u, 6 * u, u, c, LV_OPA_70);
        bar(t, 5 * u, 8 * u, 6 * u, u, u / 2, NP_C_BG, LV_OPA_60);
        break;
    case NP_ICON_DEVICE:
        bar(t, 4 * u, 4 * u, 8 * u, 6 * u, u, c, LV_OPA_70);
        bar(t, 7 * u, 11 * u, 2 * u, u, u / 2, c, LV_OPA_50);
        break;
    case NP_ICON_CAMERA:
        bar(t, 3 * u, 5 * u, 10 * u, 7 * u, u, c, LV_OPA_50);
        ring(t, 6 * u, 7 * u, 4 * u, u, c);
        break;
    case NP_ICON_CLOCK:
        ring(t, 3 * u, 3 * u, 10 * u, u, c);
        bar(t, 8 * u, 5 * u, u, 4 * u, u / 2, c, LV_OPA_70);
        bar(t, 8 * u, 8 * u, 3 * u, u, u / 2, c, LV_OPA_70);
        break;
    case NP_ICON_SETTINGS:
        ring(t, 4 * u, 4 * u, 8 * u, u, c);
        bar(t, 7 * u, 2 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 7 * u, 12 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 2 * u, 7 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 12 * u, 7 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        break;
    case NP_ICON_STORE:
        bar(t, 3 * u, 4 * u, 10 * u, 3 * u, u, c, LV_OPA_60);
        bar(t, 4 * u, 8 * u, 8 * u, 4 * u, u / 2, c, LV_OPA_40);
        break;
    case NP_ICON_AI:
        bar(t, 6 * u, 3 * u, 4 * u, 10 * u, u, c, LV_OPA_50);
        bar(t, 3 * u, 6 * u, 10 * u, 4 * u, u, c, LV_OPA_70);
        bar(t, 7 * u, 7 * u, 2 * u, 2 * u, u, c, LV_OPA_COVER);
        break;
    case NP_ICON_TIMER:
        ring(t, 4 * u, 4 * u, 8 * u, u, c);
        bar(t, 7 * u, 2 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 7 * u, 6 * u, u, 3 * u, u / 2, c, LV_OPA_70);
        break;
    case NP_ICON_ABOUT:
        ring(t, 4 * u, 4 * u, 8 * u, u, c);
        bar(t, 7 * u, 6 * u, 2 * u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 7 * u, 8 * u, 2 * u, 3 * u, u / 2, c, LV_OPA_COVER);
        break;
    case NP_ICON_TODO:
        bar(t, 3 * u, 4 * u, 3 * u, 3 * u, u, c, LV_OPA_70);
        bar(t, 8 * u, 5 * u, 5 * u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 3 * u, 9 * u, 3 * u, 3 * u, u, c, LV_OPA_40);
        bar(t, 8 * u, 10 * u, 5 * u, u, u / 2, c, LV_OPA_70);
        break;
    case NP_ICON_CALENDAR:
        bar(t, 3 * u, 3 * u, 10 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 3 * u, 6 * u, 10 * u, 8 * u, u, c, LV_OPA_30);
        bar(t, 6 * u, 8 * u, 3 * u, 3 * u, u / 2, c, LV_OPA_COVER);
        break;
    case NP_ICON_STOPWATCH:
        ring(t, 4 * u, 5 * u, 8 * u, u, c);
        bar(t, 7 * u, 2 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 8 * u, 7 * u, u, 2 * u, u / 2, c, LV_OPA_COVER);
        break;
    case NP_ICON_CONVERT:
        bar(t, 3 * u, 6 * u, 9 * u, u, u / 2, c, LV_OPA_70);
        bar(t, 10 * u, 4 * u, 2 * u, 3 * u, u / 2, c, LV_OPA_70);
        bar(t, 4 * u, 10 * u, 9 * u, u, u / 2, c, LV_OPA_50);
        bar(t, 4 * u, 9 * u, 2 * u, 3 * u, u / 2, c, LV_OPA_50);
        break;
    case NP_ICON_POMO:
        /* tomato: body ring + leaf stub */
        ring(t, 3 * u, 5 * u, 10 * u, u, c);
        bar(t, 7 * u, 2 * u, 2 * u, 2 * u, u / 2, c, LV_OPA_70);
        bar(t, 4 * u, 9 * u, 8 * u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 6 * u, 11 * u, 4 * u, u, u / 2, c, LV_OPA_50);
        break;
    case NP_ICON_BOOK:
        bar(t, 3 * u, 4 * u, 10 * u, 8 * u, u, c, LV_OPA_30);
        bar(t, 8 * u, 4 * u, u, 8 * u, u / 2, c, LV_OPA_70);
        bar(t, 4 * u, 6 * u, 3 * u, u, u / 2, c, LV_OPA_COVER);
        bar(t, 4 * u, 8 * u, 3 * u, u, u / 2, c, LV_OPA_70);
        bar(t, 9 * u, 6 * u, 3 * u, u, u / 2, c, LV_OPA_50);
        break;
    case NP_ICON_SKETCH:
        /* pencil over a stroke */
        bar(t, 3 * u, 10 * u, 9 * u, u, u / 2, c, LV_OPA_50);
        bar(t, 9 * u, 3 * u, 3 * u, 6 * u, u / 2, c, LV_OPA_70);
        bar(t, 10 * u, 2 * u, u, u, u / 2, c, LV_OPA_COVER);
        break;
    default:
        ring(t, 5 * u, 5 * u, 6 * u, u, c);
        break;
    }
    return t;
}

void np_screen_style(lv_obj_t *scr)
{
    lv_obj_set_style_bg_color(scr, lv_color_hex(NP_C_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}
