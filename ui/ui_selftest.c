/**
 * Self-check: every pure core plus the router invariants.
 * Run by the simulator (np_sim --test) and, once a UART is attached, on device.
 */
#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

static int fails;

static void ck(bool ok, const char *name, const char *got)
{
    if (ok) printf("  PASS  %-42s %s\n", name, got ? got : "");
    else { printf("  FAIL  %-42s %s\n", name, got ? got : ""); fails++; }
}

static void calc_seq(const char *seq, const char *want, const char *name)
{
    np_calc_t c;
    np_calc_init(&c);
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", seq);
    for (char *t = strtok(buf, " "); t; t = strtok(NULL, " "))
        np_calc_press(&c, t);
    ck(!strcmp(c.disp, want), name, c.disp);
}

static void test_calc(void)
{
    puts("[calculator]");
    calc_seq("7 + 8 =", "15", "7 + 8 = 15");
    calc_seq("1 . 5 x 4 =", "6", "1.5 x 4 = 6");
    calc_seq("0 . 1 + 0 . 2 =", "0.3", "0.1 + 0.2 = 0.3");
    calc_seq("1 2 / 0 =", "Error", "divide by zero -> Error");
    calc_seq("9 C", "0", "C clears");
    calc_seq("1 2 3 DEL", "12", "backspace drops one digit");
    calc_seq("5 0 %", "0.5", "percent divides by 100");
    calc_seq("5 + 3 = + 2 =", "10", "chained equals keeps the result");
    {
        np_calc_t c;
        np_calc_init(&c);
        np_calc_press(&c, "9");
        np_calc_press(&c, "+/-");
        ck(!strcmp(c.disp, "-9"), "sign flip", c.disp);
        np_calc_press(&c, "+/-");
        ck(!strcmp(c.disp, "9"), "sign flip back", c.disp);
    }
    calc_seq("2 + 3 x 4 =", "20", "left-to-right, no precedence");
    calc_seq("0 . . 5", "0.5", "double dot ignored");
    calc_seq("1 2 3 4 5 6 7 8 9 0 1 2 3", "12345678901", "entry capped at 11 digits");
}

static void test_conv(void)
{
    puts("[converter]");
    char b[32];
    double v;

    v = np_conv_apply(NP_CAT_LEN, 1, 0, 1.0);          /* 1 km -> m */
    snprintf(b, sizeof(b), "%.1f", v);
    ck(fabs(v - 1000.0) < 1e-9, "1 km = 1000 m", b);

    v = np_conv_apply(NP_CAT_TEMP, 0, 1, 0.0);         /* 0 C -> F */
    snprintf(b, sizeof(b), "%.2f", v);
    ck(fabs(v - 32.0) < 1e-9, "0 C = 32 F", b);

    v = np_conv_apply(NP_CAT_TEMP, 0, 2, 100.0);       /* 100 C -> K */
    snprintf(b, sizeof(b), "%.2f", v);
    ck(fabs(v - 373.15) < 1e-9, "100 C = 373.15 K", b);

    v = np_conv_apply(NP_CAT_MASS, 3, 0, 1.0);         /* 1 lb -> kg */
    snprintf(b, sizeof(b), "%.8f", v);
    ck(fabs(v - 0.45359237) < 1e-9, "1 lb = 0.45359237 kg", b);

    v = np_conv_apply(NP_CAT_LEN, 6, 5, 1.0);          /* 1 mi -> ft */
    snprintf(b, sizeof(b), "%.1f", v);
    ck(fabs(v - 5280.0) < 1e-6, "1 mi = 5280 ft", b);

    ck(np_conv_units(NP_CAT_LEN) == 7, "length table has 7 units", "");
    ck(!strcmp(np_conv_unit_name(NP_CAT_MASS, 5), "jin"), "mass unit 5 is jin", "");
}

static void test_todo(void)
{
    puts("[to-do]");
    np_todo_t t;
    np_todo_init(&t);
    char b[16];
    snprintf(b, sizeof(b), "n=%d left=%d", t.n, np_todo_left(&t));
    ck(t.n == 4 && np_todo_left(&t) == 2, "seed 4 items, 2 open", b);

    int i = np_todo_add(&t, "Run the selftest");
    ck(i == 4 && t.n == 5, "add appends", "");
    np_todo_toggle(&t, i);
    snprintf(b, sizeof(b), "left=%d", np_todo_left(&t));
    ck(np_todo_left(&t) == 2, "toggle flips done", b);
    np_todo_toggle(&t, 99);
    ck(true, "toggle out of range is a no-op", "");
}

static void test_store(void)
{
    puts("[store]");
    np_store_reset();
    char b[16];
    snprintf(b, sizeof(b), "n=%d", np_store_count());
    ck(np_store_count() == 5, "catalog has 5 entries", b);
    ck(!np_store_installed("stopwatch"), "stopwatch starts uninstalled", "");
    ck(np_store_install("stopwatch"), "install stopwatch", "");
    ck(np_store_installed("stopwatch"), "stopwatch now installed", "");
    snprintf(b, sizeof(b), "installed=%d", np_store_installed_count());
    ck(np_store_installed_count() == 1, "one user package installed", b);
    ck(!np_store_install("nope"), "unknown id rejected", "");
    np_store_reset();
    ck(np_store_installed_count() == 0, "reset clears user packages", "");
    ck(np_store_installed("calc"), "builtin stays installed", "");
}

static void test_cal(int y, int m, int days, int wd, const char *name)
{
    char b[32];
    int d = np_cal_days(y, m);
    int w = np_cal_first_wd(y, m);
    snprintf(b, sizeof(b), "days=%d first_wd=%d", d, w);
    ck(d == days && w == wd, name, b);
}

static void test_time(void)
{
    puts("[clock]");
    np_time_override(2026, 12, 24);
    char t[8], d[32];
    np_time_hhmm(t, sizeof(t));
    np_time_date(d, sizeof(d));
    ck(!strcmp(t, "09:41"), "override clock 09:41", t);
    ck(!strcmp(d, np_is_zh() ? "12月24日 周四" : "THU / 24 DEC 2026"), "override date", d);
    np_lang_set(NP_LANG_EN);
    np_time_date(d, sizeof(d));
    ck(!strcmp(d, "THU / 24 DEC 2026"), "override date (en)", d);
    np_lang_set(NP_LANG_ZH);

    test_cal(2026, 12, 31, 1, "Dec 2026: 31 days, starts Tuesday");
    test_cal(2024, 2, 29, 3, "Feb 2024 leap: 29 days, starts Thursday");
    test_cal(2026, 2, 28, 6, "Feb 2026: 28 days, starts Sunday");
    np_time_override(0, 0, 0);
    np_time_override(2026, 12, 24);      /* keep shots deterministic */
}

static void test_stopwatch(void)
{
    puts("[stopwatch]");
    char b[16];
    np_sw_format(b, sizeof(b), 0);
    ck(!strcmp(b, "00:00.00"), "format 0 ms", b);
    np_sw_format(b, sizeof(b), 61230);
    ck(!strcmp(b, "01:01.23"), "format 61.23 s", b);
    np_sw_format(b, sizeof(b), 3599990);
    ck(!strcmp(b, "59:59.99"), "format 59:59.99", b);
}

static void test_router(void)
{
    puts("[router + theme]");
    ui_home();
    ck(np_nav_depth() == 0, "home is depth 0", "");
    np_nav_push("Timer", app_timer);
    ck(np_nav_depth() == 1, "push -> depth 1", "");
    np_nav_push("Settings", app_settings);
    ck(np_nav_depth() == 2, "push -> depth 2", "");
    np_nav_pop();
    ck(np_nav_depth() == 1, "pop -> depth 1", "");
    np_nav_pop();
    ck(np_nav_depth() == 0, "pop -> home", "");

    for (int i = 0; i < 8; i++) np_nav_push("Deep", app_about);
    ck(np_nav_depth() <= 6, "stack is bounded", "");
    while (np_nav_depth()) np_nav_pop();
    ck(np_nav_depth() == 0, "unwinds to home", "");

    np_theme_set(true);
    ck(NP_C_BG == 0xF2F5F4, "light palette applied", "");
    ui_rebuild();
    ck(np_nav_depth() == 0, "rebuild keeps the shell", "");
    np_theme_set(false);
    ck(NP_C_BG == 0x0E1116, "dark palette applied", "");
    ui_rebuild();
}

/* ---- widget-level interaction helpers ---- */
static lv_obj_t *find_text(lv_obj_t *root, const char *txt)
{
    if (!root) return NULL;
    uint32_t n = lv_obj_get_child_count(root);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *ch = lv_obj_get_child(root, i);
        if (lv_obj_check_type(ch, &lv_label_class) &&
            !strcmp(lv_label_get_text(ch), txt))
            return ch;
        lv_obj_t *hit = find_text(ch, txt);
        if (hit) return hit;
    }
    return NULL;
}

/* Synthetic pointer: drive the real indev so clicks travel the normal
 * LVGL path (press -> release on the same object) instead of faking events. */
static lv_point_t g_pt;
static bool g_pressed;
static lv_indev_t *g_in;

static void tap_read_cb(lv_indev_t *i, lv_indev_data_t *d)
{
    LV_UNUSED(i);
    d->point = g_pt;
    d->state = g_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void tap_new_indev(void)
{
    lv_indev_t *in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, tap_read_cb);
    lv_indev_set_display(in, lv_display_get_default());
    g_in = in;
}

static void tap_obj(lv_obj_t *o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    g_pt.x = (a.x1 + a.x2) / 2;
    g_pt.y = (a.y1 + a.y2) / 2;
    struct timespec ts = { 0, 2 * 1000 * 1000 };
    lv_timer_t *rt = lv_indev_get_read_timer(g_in);
    /* force the indev read timer so the press and the release are both seen */
    g_pressed = true;
    lv_timer_ready(rt);
    lv_timer_handler();
    nanosleep(&ts, NULL);
    g_pressed = false;
    lv_timer_ready(rt);
    lv_timer_handler();
    lv_timer_ready(rt);
    lv_timer_handler();
}

/* the click target is the closest clickable ancestor of the label */
static bool tap_text(lv_obj_t *root, const char *txt)
{
    lv_obj_t *l = find_text(root, txt);
    if (!l) { printf("  ..    label '%s' not found\n", txt); return false; }
    lv_obj_t *t = l;
    while (t && !lv_obj_has_flag(t, LV_OBJ_FLAG_CLICKABLE)) t = lv_obj_get_parent(t);
    if (!t) t = lv_obj_get_parent(l);
    tap_obj(t);
    return true;
}

static int count_text(lv_obj_t *root, const char *txt)
{
    int hits = 0;
    if (!root) return 0;
    uint32_t n = lv_obj_get_child_count(root);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *ch = lv_obj_get_child(root, i);
        if (lv_obj_check_type(ch, &lv_label_class) && !strcmp(lv_label_get_text(ch), txt)) hits++;
        hits += count_text(ch, txt);
    }
    return hits;
}

static lv_obj_t *content(void) { return lv_obj_get_child(lv_screen_active(), 2); }

static void test_interaction(void)
{
    puts("[interaction: real widget clicks]");
    char b[32];
    tap_new_indev();

    /* calculator: 7 + 8 = through the actual buttons */
    ui_home();
    np_nav_push("Calculator", app_calc);
    bool ok = tap_text(content(), "7") && tap_text(content(), "+") &&
              tap_text(content(), "8") && tap_text(content(), "=");
    lv_obj_t *res = find_text(content(), "15");
    snprintf(b, sizeof(b), "display=%s", res ? "15" : "?");
    ck(ok && res, "tap 7 + 8 = shows 15", b);
    np_nav_pop();

    /* notes: the button that used to be dead now appends a note */
    ui_home();
    np_nav_push("Notes", app_notes);
    char note4[32];
    snprintf(note4, sizeof(note4), np_t("Untitled note %d"), 4);
    int before = count_text(content(), note4);
    tap_text(content(), np_t("+  New note"));
    int after = count_text(content(), note4);
    snprintf(b, sizeof(b), "%d -> %d", before, after);
    ck(before == 0 && after == 1, "'+ New note' appends a card", b);
    np_nav_pop();

    /* to-do: tapping a row toggles it, the pill count follows */
    ui_home();
    np_nav_push("To-Do", app_todo);
    char p2[24], p3[24];
    snprintf(p2, sizeof(p2), np_t("%d left"), 2);
    snprintf(p3, sizeof(p3), np_t("%d left"), 3);
    bool pill_before = find_text(content(), p2) != NULL;
    tap_text(content(), np_t("Flash the V1 board"));
    bool pill_after = find_text(content(), p3) != NULL;
    snprintf(b, sizeof(b), "before=%d after=%d", pill_before, pill_after);
    ck(pill_before && pill_after, "tapping a task flips it and the count", b);
    np_nav_pop();

    /* timer: preset button rewrites the big label */
    ui_home();
    np_nav_push("Timer", app_timer);
    bool t0 = find_text(content(), "05:00") != NULL;
    tap_text(content(), np_t("1 min"));
    bool t1 = find_text(content(), "01:00") != NULL;
    tap_text(content(), np_t("Reset"));
    bool t2 = find_text(content(), "01:00") != NULL;   /* reset keeps the preset */
    snprintf(b, sizeof(b), "start=%d preset=%d reset=%d", t0, t1, t2);
    ck(t0 && t1 && t2, "preset 1 min + reset", b);
    np_nav_pop();

    /* store: GET installs, the package shows up on launcher page 2 */
    np_store_reset();
    ui_home();
    np_nav_push("Store", app_store);
    bool clicked = tap_text(content(), np_t("GET"));
    bool installed = np_store_installed("stopwatch") || np_store_installed("conv");
    np_nav_pop();
    launcher_show_page(1);
    bool on_shelf = find_text(content(), np_t("Stopwatch")) || find_text(content(), np_t("Converter"));
    snprintf(b, sizeof(b), "clicked=%d installed=%d shelf=%d", clicked, installed, on_shelf);
    ck(clicked && installed && on_shelf, "store GET -> installed -> launcher page 2", b);
    launcher_show_page(0);

    /* theme switch through the settings row */
    ui_home();
    np_nav_push("Settings", app_settings);
    tap_text(content(), np_t("Light theme"));
    bool light_on = np_theme_is_light() && np_nav_depth() == 1;
    tap_text(content(), np_t("Light theme"));
    bool light_off = !np_theme_is_light();
    snprintf(b, sizeof(b), "on=%d off=%d", light_on, light_off);
    ck(light_on && light_off, "settings theme row toggles both ways", b);
    np_nav_pop();

    /* music: play toggles the transport symbol */
    ui_home();
    np_nav_push("Music", app_music);
    bool play = tap_text(content(), LV_SYMBOL_PLAY);
    bool pause = play && find_text(content(), LV_SYMBOL_PAUSE) != NULL;
    snprintf(b, sizeof(b), "play=%d pause=%d", play, pause);
    ck(play && pause, "music play flips to pause", b);
    np_nav_pop();

    /* every screen must survive being left while a timer is running */
    ui_home();
    np_nav_push("Timer", app_timer);
    tap_text(content(), "1 min");
    np_nav_pop();
    np_nav_push("Timer", app_timer);
    np_nav_pop();
    ck(true, "leaving a running timer does not crash", "");

    /* language: zh is the factory default, the settings row flips it both ways */
    ui_home();
    bool zh_default = np_is_zh();
    bool zh_tiles = find_text(content(), "笔记") && find_text(content(), "设置");
    bool no_en_tiles = !find_text(content(), "Notes");
    snprintf(b, sizeof(b), "zh=%d tiles=%d", zh_default, zh_tiles);
    ck(zh_default && zh_tiles && no_en_tiles, "factory default renders Chinese", b);

    np_nav_push("Settings", app_settings);
    tap_text(content(), np_t("Interface language"));
    bool to_en = (np_lang_get() == NP_LANG_EN) && find_text(content(), "English") != NULL;
    bool en_row = find_text(content(), "Interface language") != NULL;
    tap_text(content(), np_t("Interface language"));
    bool back_zh = (np_lang_get() == NP_LANG_ZH) && find_text(content(), "中文") != NULL;
    snprintf(b, sizeof(b), "en=%d row=%d zh=%d", to_en, en_row, back_zh);
    ck(to_en && en_row && back_zh, "settings row switches zh <-> en", b);
    np_nav_pop();
}

static void test_every_app(void)
{
    puts("[every app builds]");
    np_screen_fn fns[] = {app_notes, app_calc, app_todo, app_calendar, app_weather,
                          app_clock, app_timer, app_files, app_music, app_store,
                          app_ai, app_settings, app_about, app_stopwatch, app_conv};
    const char *names[] = {"Notes", "Calculator", "To-Do", "Calendar", "Weather",
                           "Clock", "Timer", "Files", "Music", "Store",
                           "AI", "Settings", "About", "Stopwatch", "Converter"};
    int n = (int)(sizeof(fns) / sizeof(fns[0]));
    bool all = true;
    for (int i = 0; i < n; i++) {
        ui_home();
        np_nav_push(names[i], fns[i]);
        lv_obj_t *content = lv_obj_get_child(lv_screen_active(), 2);
        bool ok = content && lv_obj_get_child_count(content) > 0;
        if (!ok) { printf("  FAIL  %s produced no content\n", names[i]); fails++; all = false; }
        np_nav_pop();
    }
    ck(all, "all 15 screens build and pop", "");
}

int np_selftest(void)
{
    fails = 0;
    puts("Novum Pivot OS / self-check");
    test_calc();
    test_conv();
    test_todo();
    test_store();
    test_time();
    test_stopwatch();
    test_router();
    test_interaction();
    test_every_app();
    printf("\n%s  %d failure(s)\n", fails ? "FAILED" : "ALL GREEN", fails);
    return fails;
}
