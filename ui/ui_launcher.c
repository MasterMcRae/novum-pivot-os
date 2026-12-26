#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>

#define PER_PAGE 12

typedef struct { const char *name; int icon; np_screen_fn fn; const char *script_id; } tile_t;

static int g_page;

static void stub(lv_obj_t *c)
{
    lv_obj_t *box = np_card(c);
    lv_obj_set_size(box, lv_pct(100), 110);
    np_lbl_fill(box, "Not installed", NP_F_B, NP_C_T1);
    lv_obj_t *s = np_lbl_fill(box, "Reserved slot. This module ships in a later drop.",
                              NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(s, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s, lv_pct(100));
}

static void tap_cb(lv_event_t *e)
{
    const tile_t *t = (const tile_t *)lv_event_get_user_data(e);
    if (t->script_id) { app_script_open(t->script_id); return; }
    np_nav_push(t->name, t->fn);
}

/* page 0: the twelve that ship with the system */
static tile_t TILES0[] = {
    {"Notes",      NP_ICON_NOTE,     app_notes},
    {"Calculator", NP_ICON_CALC,     app_calc},
    {"To-Do",      NP_ICON_TODO,     app_todo},
    {"Calendar",   NP_ICON_CALENDAR, app_calendar},
    {"Weather",    NP_ICON_WEATHER,  app_weather},
    {"Clock",      NP_ICON_CLOCK,    app_clock},
    {"Timer",      NP_ICON_TIMER,    app_timer},
    {"Music",      NP_ICON_MUSIC,    app_music},
    {"Files",      NP_ICON_FILES,    app_files},
    {"Settings",   NP_ICON_SETTINGS, app_settings},
    {"Store",      NP_ICON_STORE,    app_store},
    {"AI",         NP_ICON_AI,       app_ai},
};

/* page 1: installed packages (from the store's own state), then reserved slots */
typedef struct { const char *id; const char *name; int icon; np_screen_fn fn; } pkg_tile_t;
static pkg_tile_t PKG_TILES[] = {
    {"stopwatch", "Stopwatch", NP_ICON_STOPWATCH, app_stopwatch},
    {"conv",      "Converter", NP_ICON_CONVERT,   app_conv},
    {"pomo",      "Pomodoro",  NP_ICON_POMO,      app_pomo},
    {"snake",     "Snake",     NP_ICON_GAME,      app_snake},
    {"reader",    "Reader",    NP_ICON_BOOK,      app_reader},
    {"sketch",    "Sketch",    NP_ICON_SKETCH,    app_sketch},
};
static tile_t TILES1[PER_PAGE];
static tile_t TILES1R[PER_PAGE];
static int    n1, n1r;

void launcher_show_page(int p)
{
    g_page = p ? 1 : 0;
    ui_home();
}

static void build_page1(void)
{
    n1 = 0;
    for (size_t i = 0; i < sizeof(PKG_TILES) / sizeof(PKG_TILES[0]) && n1 < PER_PAGE; i++)
        if (np_store_installed(PKG_TILES[i].id))
            TILES1[n1++] = (tile_t){PKG_TILES[i].name, PKG_TILES[i].icon, PKG_TILES[i].fn, NULL};

    /* installed .pva packages that have no compiled screen */
    for (int i = 0; i < np_store_count() && n1 < PER_PAGE; i++) {
        const np_store_app_t *a = np_store_at(i);
        if (!(a->flags & NP_PKG_SCRIPT) || !a->installed) continue;
        TILES1[n1].name = a->name;
        TILES1[n1].icon = a->icon;
        TILES1[n1].fn = NULL;
        TILES1[n1].script_id = a->id;
        n1++;
    }

    /* more installed apps than one page can show: last slot becomes the store */
    if (n1 >= PER_PAGE) {
        int avail = 0;
        for (size_t i = 0; i < sizeof(PKG_TILES) / sizeof(PKG_TILES[0]); i++)
            if (np_store_installed(PKG_TILES[i].id)) avail++;
        for (int i = 0; i < np_store_count(); i++) {
            const np_store_app_t *a = np_store_at(i);
            if ((a->flags & NP_PKG_SCRIPT) && a->installed) avail++;
        }
        if (avail > n1) {
            static char MORE_LABEL[20];
            snprintf(MORE_LABEL, sizeof(MORE_LABEL), "%d apps", avail);
            TILES1[PER_PAGE - 1] = (tile_t){MORE_LABEL, NP_ICON_STORE, app_store, NULL};
        }
    }

    n1r = 0;
    TILES1R[n1r++] = (tile_t){"Games",   NP_ICON_GAME,   stub, NULL};
    TILES1R[n1r++] = (tile_t){"Devices", NP_ICON_DEVICE, stub, NULL};
    TILES1R[n1r++] = (tile_t){"Camera",  NP_ICON_CAMERA, stub, NULL};
}

/* what the shelf looks like before anything has been installed */
static void build_empty_shelf(lv_obj_t *c)
{
    lv_obj_t *card = np_card(c);
    lv_obj_set_size(card, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(card, 14, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 4, 0);
    np_label(card, "Shelf is empty", NP_F_B, NP_C_T1);
    lv_obj_t *h = np_lbl_fill(card, "Apps you install from the Store appear here, "
                                    "next to the reserved slots below.", NP_F_XS, NP_C_T3);
    lv_obj_set_width(h, lv_pct(100));
}

static void set_page(int p)
{
    g_page = p ? 1 : 0;
    ui_home();
}

static void dot_cb(lv_event_t *e)
{
    set_page((int)(intptr_t)lv_event_get_user_data(e));
}

static void grid_gesture(lv_event_t *e)
{
    lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_active());
    if (d == LV_DIR_LEFT)  set_page(1);
    if (d == LV_DIR_RIGHT) set_page(0);
    LV_UNUSED(e);
}

static void build_dots(lv_obj_t *c)
{
    lv_obj_t *dots = np_box(c);
    lv_obj_set_size(dots, lv_pct(100), 10);
    lv_obj_set_flex_flow(dots, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(dots, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(dots, 5, 0);
    for (int i = 0; i < 2; i++) {
        bool on = (i == g_page);
        lv_obj_t *d = lv_obj_create(dots);
        lv_obj_remove_style_all(d);
        lv_obj_set_size(d, on ? 16 : 5, 5);
        lv_obj_set_style_radius(d, 3, 0);
        lv_obj_set_style_bg_color(d, lv_color_hex(on ? NP_C_ACC : NP_C_T3), 0);
        lv_obj_set_style_bg_opa(d, on ? LV_OPA_COVER : LV_OPA_50, 0);
        lv_obj_add_flag(d, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_ext_click_area(d, 8);
        lv_obj_add_event_cb(d, dot_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }
}

static void build_grid(lv_obj_t *c, tile_t *tiles, int n)
{
    lv_obj_t *grid = np_box(c);
    int rows = (n + 3) / 4;
    if (rows < 1) rows = 1;
    lv_obj_set_width(grid, lv_pct(100));
    lv_obj_set_height(grid, rows * 74 + (rows - 1) * 9);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(grid, 9, 0);
    lv_obj_set_style_pad_column(grid, 2, 0);
    lv_obj_add_event_cb(grid, grid_gesture, LV_EVENT_GESTURE, NULL);

    for (int i = 0; i < n; i++) {
        lv_obj_t *t = np_box(grid);
        lv_obj_set_size(t, 73, 74);
        lv_obj_set_flex_flow(t, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(t, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_row(t, 5, 0);
        lv_obj_set_style_radius(t, 12, 0);
        lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(t, tap_cb, LV_EVENT_CLICKED, (void *)&tiles[i]);

        np_icon(t, tiles[i].icon, 45);
        lv_obj_t *l = np_label(t, tiles[i].name, NP_F_XS, NP_C_T2);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    }
}

static void open_store_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    np_nav_push("Store", app_store);
}

static void build_widget(lv_obj_t *c)
{
    lv_obj_t *w = np_card(c);
    lv_obj_set_width(w, lv_pct(100));
    lv_obj_set_height(w, 62);
    lv_obj_set_flex_flow(w, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(w, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(w, 14, 0);
    lv_obj_set_style_pad_ver(w, 0, 0);
    np_icon(w, NP_ICON_WEATHER, 38);

    lv_obj_t *col = np_box(w);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);

    char date[32];
    np_time_date(date, sizeof(date));
    np_label(col, "Chengdu  12°", NP_F_S, NP_C_T1);
    np_label(col, date, NP_F_XS, NP_C_T3);
    np_label(w, LV_SYMBOL_RIGHT, NP_F_S, NP_C_T3);
}

void launcher_build(lv_obj_t *c)
{
    if (g_page == 0) {
        build_grid(c, TILES0, (int)(sizeof(TILES0) / sizeof(TILES0[0])));
    } else {
        build_page1();
        if (n1) {
            np_sect(c, "YOUR APPS");
            build_grid(c, TILES1, n1);
        } else {
            np_sect(c, "YOUR APPS");
            build_empty_shelf(c);
        }
        np_sect(c, "RESERVED SLOTS");
        build_grid(c, TILES1R, n1r);
    }

    build_dots(c);

    if (g_page == 0) {
        build_widget(c);
    } else {
        lv_obj_t *b = np_btn(c, "Get more in Store", false);
        lv_obj_set_width(b, lv_pct(100));
        lv_obj_add_event_cb(b, open_store_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_t *hint = np_label(c, "Swipe right / tap the dots to go back", NP_F_XS, NP_C_T3);
        lv_obj_set_width(hint, lv_pct(100));
        lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    }
}
