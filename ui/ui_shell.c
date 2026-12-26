/**
 * Novum Pivot OS — shell: status bar, nav bar, content area, dock, router.
 * One foreground screen at a time (fast-first principle).
 */
#include "ui.h"
#include "ui_theme.h"
#include "ui_i18n.h"
#include "core.h"
#include <stdio.h>

#define STACK_MAX 6

typedef struct { const char *title; np_screen_fn fn; } entry_t;

static lv_obj_t *g_scr, *g_bar, *g_nav, *g_title, *g_content, *g_dock, *g_clock;
static entry_t   g_stack[STACK_MAX];
static int       g_depth;

/* ---------------- status bar ---------------- */
static void clock_tick(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (!g_clock || !lv_obj_is_valid(g_clock)) return;
    char b[8];
    np_time_hhmm(b, sizeof(b));
    lv_label_set_text(g_clock, b);
}

static void build_bar(lv_obj_t *scr)
{
    g_bar = np_box(scr);
    lv_obj_set_size(g_bar, NP_W, NP_BAR_H);
    lv_obj_set_style_bg_color(g_bar, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_bg_opa(g_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(g_bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(g_bar, 1, 0);
    lv_obj_set_style_border_color(g_bar, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_flex_flow(g_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(g_bar, 12, 0);
    lv_obj_set_style_pad_column(g_bar, 6, 0);

    char hhmm[8];
    np_time_hhmm(hhmm, sizeof(hhmm));
    g_clock = np_label(g_bar, hhmm, NP_F_S, NP_C_T1);

    lv_obj_t *sp = np_box(g_bar);
    lv_obj_set_flex_grow(sp, 1);
    lv_obj_set_height(sp, 1);

    np_label(g_bar, LV_SYMBOL_WIFI, NP_F_XS, NP_C_T2);
    np_label(g_bar, LV_SYMBOL_BATTERY_3, NP_F_XS, NP_C_ACC);
    np_label(g_bar, "82%", NP_F_XS, NP_C_T2);

    static lv_timer_t *clk;
    if (!clk) clk = lv_timer_create(clock_tick, 1000, NULL);
}

/* ---------------- nav bar ---------------- */
static void back_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    np_nav_pop();
}

static void build_nav(lv_obj_t *scr)
{
    g_nav = np_box(scr);
    lv_obj_set_size(g_nav, NP_W, NP_NAV_H);
    lv_obj_set_style_bg_color(g_nav, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_bg_opa(g_nav, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(g_nav, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(g_nav, 1, 0);
    lv_obj_set_style_border_color(g_nav, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_flex_flow(g_nav, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_nav, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(g_nav, 6, 0);
    lv_obj_set_style_pad_column(g_nav, 6, 0);

    lv_obj_t *bk = lv_button_create(g_nav);
    lv_obj_set_size(bk, 40, 39);
    lv_obj_set_style_bg_opa(bk, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(bk, 0, 0);
    lv_obj_add_event_cb(bk, back_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *bl = lv_label_create(bk);
    lv_label_set_text(bl, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(bl, lv_color_hex(NP_C_T2), 0);
    lv_obj_center(bl);

    g_title = np_label(g_nav, "", NP_F_T20, NP_C_T1);
    lv_obj_set_style_pad_left(g_title, 4, 0);
}

/* ---------------- dock ---------------- */
static void dock_home_cb(lv_event_t *e) { LV_UNUSED(e); ui_home(); }
static void dock_notes_cb(lv_event_t *e) { LV_UNUSED(e); np_nav_push("Notes", app_notes); }
static void dock_music_cb(lv_event_t *e) { LV_UNUSED(e); np_nav_push("Music", app_music); }
static void dock_file_cb(lv_event_t *e) { LV_UNUSED(e); np_nav_push("Files", app_files); }

static void dock_btn(lv_obj_t *dock, const char *sym, bool on, lv_event_cb_t cb)
{
    lv_obj_t *b = lv_button_create(dock);
    lv_obj_set_size(b, NP_W / 4, NP_DOCK_H);
    lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_radius(b, 0, 0);
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, sym);
    lv_obj_set_style_text_font(l, NP_F_T20, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(on ? NP_C_ACC : NP_C_T2), 0);
    lv_obj_center(l);
}

static void build_dock(lv_obj_t *scr)
{
    g_dock = np_box(scr);
    lv_obj_set_size(g_dock, NP_W, NP_DOCK_H);
    lv_obj_set_style_bg_color(g_dock, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_bg_opa(g_dock, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(g_dock, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(g_dock, 1, 0);
    lv_obj_set_style_border_color(g_dock, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_flex_flow(g_dock, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(g_dock, LV_FLEX_ALIGN_SPACE_AROUND, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(g_dock, 0, 0);

    dock_btn(g_dock, LV_SYMBOL_HOME,    true,  dock_home_cb);
    dock_btn(g_dock, LV_SYMBOL_EDIT,    false, dock_notes_cb);
    dock_btn(g_dock, LV_SYMBOL_AUDIO,   false, dock_music_cb);
    dock_btn(g_dock, LV_SYMBOL_DIRECTORY, false, dock_file_cb);
}

/* ---------------- router ---------------- */
static void render_depth(void)
{
    bool app = g_depth > 0;
    if (app) {
        lv_obj_remove_flag(g_nav, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_dock, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(g_title, np_t(g_stack[g_depth - 1].title));
    } else {
        lv_obj_add_flag(g_nav, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(g_dock, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_update_layout(g_scr);
}

/* Screens are torn down with lv_obj_clean(), so any app that keeps a global
 * pointer to one of its labels must drop it here: the freed object address can
 * be reused by the next screen (e.g. the nav back arrow) and a stale timer would
 * then paint the clock text into someone else's widget. */
static void content_clean(void)
{
    apps_release_labels();
    lv_obj_clean(g_content);
}

void np_nav_push(const char *title, np_screen_fn fn)
{
    if (g_depth >= STACK_MAX) return;
    app_script_close_current();
    g_stack[g_depth].title = title;
    g_stack[g_depth].fn = fn;
    g_depth++;
    content_clean();
    render_depth();
    fn(g_content);
    lv_obj_update_layout(g_content);
    lv_obj_scroll_to_y(g_content, 0, LV_ANIM_OFF);
}

void np_nav_pop(void)
{
    if (g_depth == 0) return;
    app_script_close_current();
    g_depth--;
    content_clean();
    if (g_depth == 0) {
        ui_home();
        return;
    }
    render_depth();
    g_stack[g_depth - 1].fn(g_content);
    lv_obj_update_layout(g_content);
    lv_obj_scroll_to_y(g_content, 0, LV_ANIM_OFF);
}

void ui_home(void)
{
    app_script_close_current();
    g_depth = 0;
    content_clean();
    render_depth();
    extern void launcher_build(lv_obj_t *c);
    launcher_build(g_content);
    lv_obj_update_layout(g_content);
    lv_obj_scroll_to_y(g_content, 0, LV_ANIM_OFF);
}

void ui_init(void)
{
    static bool booted;
    np_fonts_init();
    if (!booted) { np_lang_set(NP_LANG_ZH); booted = true; }  /* 中文是出厂默认语言 */
    g_scr = lv_screen_active();
    np_screen_style(g_scr);
    lv_obj_set_flex_flow(g_scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(g_scr, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(g_scr, 0, 0);
    lv_obj_set_style_pad_row(g_scr, 0, 0);

    build_bar(g_scr);
    build_nav(g_scr);

    g_content = np_box(g_scr);
    lv_obj_set_width(g_content, NP_W);
    lv_obj_set_flex_grow(g_content, 1);
    lv_obj_set_style_pad_all(g_content, NP_M, 0);
    lv_obj_set_style_pad_row(g_content, 8, 0);
    lv_obj_set_flex_flow(g_content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(g_content, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_add_flag(g_content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(g_content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(g_content, LV_SCROLLBAR_MODE_OFF);

    build_dock(g_scr);

    g_depth = 0;
    ui_home();
}

int np_nav_depth(void) { return g_depth; }

void ui_refresh(void)
{
    if (g_depth == 0) { ui_home(); return; }
    content_clean();
    g_stack[g_depth - 1].fn(g_content);
    lv_obj_update_layout(g_content);
}

void ui_rebuild(void)
{
    entry_t top;
    int d = g_depth;
    if (d > 0) top = g_stack[d - 1];

    g_depth = 0;
    apps_release_labels();
    lv_obj_clean(lv_screen_active());
    ui_init();
    if (d > 0) np_nav_push(top.title, top.fn);
}

