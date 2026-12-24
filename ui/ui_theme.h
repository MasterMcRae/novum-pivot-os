/**
 * Novum Pivot OS — UI theme tokens (V1)
 * Native canvas 320 x 480 · dark default, light optional.
 * Colors are read from a runtime palette so the light theme can swap live.
 */
#pragma once
#include "lvgl.h"
#include "ui_i18n.h"

#define NP_W 320
#define NP_H 480

/* metrics: status bar 26 · nav 45 · dock 51 · margin 11 · min target 43 */
#define NP_BAR_H   26
#define NP_NAV_H   45
#define NP_DOCK_H  51
#define NP_M       11

/* Text faces: Noto Sans SC subsets (ASCII + CJK) with Montserrat as the
 * fallback for LV_SYMBOL_* glyphs. np_fonts_init() must run before the first
 * label is built (ui_init does it). */
extern lv_font_t npf_12, npf_14, npf_16, npf_20, npf_24, npf_28;
void np_fonts_init(void);

#define NP_F_H1   (&npf_28)
#define NP_F_H2   (&npf_24)
#define NP_F_T20  (&npf_20)
#define NP_F_B    (&npf_16)
#define NP_F_S    (&npf_14)
#define NP_F_XS   (&npf_12)

typedef struct {
    uint32_t bg, panel, panel2, line;
    uint32_t t1, t2, t3;
    uint32_t acc, acc2, ok, warn, err, info;
    uint32_t on_acc;      /* text on an accent fill */
} np_pal_t;

extern np_pal_t g_pal;
extern bool     g_light;

#define NP_C_BG      (g_pal.bg)
#define NP_C_PANEL   (g_pal.panel)
#define NP_C_PANEL2  (g_pal.panel2)
#define NP_C_LINE    (g_pal.line)
#define NP_C_T1      (g_pal.t1)
#define NP_C_T2      (g_pal.t2)
#define NP_C_T3      (g_pal.t3)
#define NP_C_ACC     (g_pal.acc)
#define NP_C_ACC2    (g_pal.acc2)
#define NP_C_OK      (g_pal.ok)
#define NP_C_WARN    (g_pal.warn)
#define NP_C_ERR     (g_pal.err)
#define NP_C_INFO    (g_pal.info)
#define NP_C_ON_ACC  (g_pal.on_acc)

enum {
    NP_ICON_NOTE = 0, NP_ICON_CALC, NP_ICON_MUSIC, NP_ICON_GAME,
    NP_ICON_WEATHER, NP_ICON_FILES, NP_ICON_DEVICE, NP_ICON_CAMERA,
    NP_ICON_CLOCK, NP_ICON_SETTINGS, NP_ICON_STORE, NP_ICON_AI,
    NP_ICON_TIMER, NP_ICON_ABOUT, NP_ICON_TODO, NP_ICON_CALENDAR,
    NP_ICON_STOPWATCH, NP_ICON_CONVERT,
    NP_ICON_POMO, NP_ICON_BOOK, NP_ICON_SKETCH
};

/* icon token from a .pva manifest / Lua node -> NP_ICON_* */
int np_icon_from_name(const char *name);

/* palette */
void np_theme_set(bool light);
bool np_theme_is_light(void);

/* primitives */
lv_obj_t *np_box(lv_obj_t *parent);
lv_obj_t *np_card(lv_obj_t *parent);
lv_obj_t *np_label(lv_obj_t *parent, const char *txt, const lv_font_t *f, uint32_t color);
lv_obj_t *np_row(lv_obj_t *parent, const char *title, const char *sub, bool chevron);
lv_obj_t *np_lbl_fill(lv_obj_t *parent, const char *txt, const lv_font_t *f, uint32_t color);
lv_obj_t *np_sect(lv_obj_t *parent, const char *txt);
lv_obj_t *np_btn(lv_obj_t *parent, const char *txt, bool primary);
lv_obj_t *np_pill(lv_obj_t *parent, const char *txt, uint32_t color);
lv_obj_t *np_switch(lv_obj_t *parent, bool on);
void np_divider(lv_obj_t *parent);

/* 45 x 45 tile with a drawn glyph */
lv_obj_t *np_icon(lv_obj_t *parent, int type, int size);

void np_screen_style(lv_obj_t *scr);
