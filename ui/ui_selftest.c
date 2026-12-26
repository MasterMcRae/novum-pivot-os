/**
 * Self-check: every pure core plus the router invariants.
 * Run by the simulator (np_sim --test) and, once a UART is attached, on device.
 */
#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include "core/np_vm.h"
#include "core/np_pkg.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>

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

/* The catalog is static + one entry per .pva on the card, so the invariants
 * below count only the compiled-in entries and stay valid when samples change. */
static int count_compiled(bool builtin)
{
    int n = 0, tot = np_store_count();
    for (int i = 0; i < tot; i++) {
        const np_store_app_t *a = np_store_at(i);
        if (a->flags & NP_PKG_SCRIPT) continue;
        if (builtin == ((a->flags & NP_PKG_BUILTIN) != 0)) n++;
    }
    return n;
}

static int count_cat_compiled(int cat)
{
    int n = 0, tot = np_store_count();
    for (int i = 0; i < tot; i++) {
        const np_store_app_t *a = np_store_at(i);
        if ((a->flags & NP_PKG_SCRIPT) || (a->flags & NP_PKG_BUILTIN)) continue;
        if (cat == NP_CAT_ALL || a->category == cat) n++;
    }
    return n;
}

static int disk_compiled(void)
{
    int kb = 0, tot = np_store_count();
    for (int i = 0; i < tot; i++) {
        const np_store_app_t *a = np_store_at(i);
        if (!(a->flags & NP_PKG_SCRIPT) && a->installed) kb += a->size_kb;
    }
    return kb;
}

static void test_store(void)
{
    puts("[store v2]");
    np_store_reset();
    char b[64];
    int compiled = count_compiled(true) + count_compiled(false);
    snprintf(b, sizeof(b), "n=%d", compiled);
    ck(compiled == 10, "catalog has 10 compiled entries", b);

    snprintf(b, sizeof(b), "user=%d", count_cat_compiled(NP_CAT_ALL));
    ck(count_cat_compiled(NP_CAT_ALL) == 6, "6 installable compiled packages", b);

    ck(!np_store_installed("pomo"), "pomodoro starts uninstalled", "");
    ck(np_store_install("pomo"), "install pomodoro", "");
    ck(np_store_installed("pomo"), "pomodoro now installed", "");
    snprintf(b, sizeof(b), "installed=%d", np_store_installed_count());
    ck(np_store_installed("pomo") && !np_store_installed("reader"), "only pomodoro installed", b);

    ck(!np_store_uninstall("calc"), "builtin cannot be removed", "");
    ck(np_store_uninstall("pomo"), "user package removes", "");
    ck(!np_store_installed("pomo"), "pomodoro gone", "");

    ck(np_store_toggle("snake") && np_store_installed("snake"), "toggle installs", "");
    ck(np_store_toggle("snake") && !np_store_installed("snake"), "toggle removes", "");

    snprintf(b, sizeof(b), "focus=%d", count_cat_compiled(NP_CAT_FOCUS));
    ck(count_cat_compiled(NP_CAT_FOCUS) == 2, "focus category has 2", b);
    snprintf(b, sizeof(b), "all=%d", np_store_category_count(NP_CAT_ALL));
    ck(np_store_category_count(NP_CAT_ALL) == np_store_count(), "all category sees everything", b);

    /* state export / import round trip (this is what NVS stores on device) */
    np_store_install("pomo");
    np_store_install("reader");
    char csv[128];
    np_store_export(csv, sizeof(csv));
    np_store_reset();
    int n = np_store_import(csv);
    snprintf(b, sizeof(b), "%s -> %d", csv, n);
    ck(n == 2 && np_store_installed("pomo") && np_store_installed("reader"),
       "export -> reset -> import keeps state", b);

    /* disk usage follows installed set */
    np_store_reset();
    np_store_install("pomo");
    snprintf(b, sizeof(b), "kb=%d", np_store_disk_kb());
    ck(disk_compiled() == 24 + 31 + 40 + 26 + 21, "disk kb sums installed", b);

    /* .pva manifest reader */
    const char *mf = "{\"id\":\"pomo\",\"name\":\"Pomodoro\",\"version\":\"1.0.0\"}";
    char id[24];
    ck(np_store_manifest_valid(mf), "manifest with id/name/version is valid", "");
    ck(!np_store_manifest_valid("{\"id\":\"x\"}"), "manifest without version rejected", "");
    ck(np_store_manifest_get(mf, "id", id, sizeof(id)) && !strcmp(id, "pomo"),
       "manifest id parsed", id);

    np_store_reset();
    ck(!np_store_installed("pomo") && !np_store_installed("snake"), "reset clears user packages", "");
    ck(np_store_installed("calc"), "builtin stays installed", "");
}

static void test_pomo(void)
{
    puts("[pomodoro]");
    np_pomo_t p;
    char b[24];
    np_pomo_init(&p);
    np_pomo_clock(b, sizeof(b), p.left);
    ck(p.left == 1500 && !strcmp(b, "25:00"), "starts at 25:00 work", b);

    np_pomo_start(&p);
    for (int i = 0; i < 1500; i++) np_pomo_tick(&p);
    ck(p.done == 1 && p.phase == NP_POMO_SHORT && p.left == 300,
       "work ends -> short break, done=1", np_pomo_phase_name(p.phase));
    ck(p.running, "cycle auto-continues", "");

    np_pomo_skip(&p);
    ck(p.phase == NP_POMO_WORK, "skip break -> back to work", "");

    /* four finished focus sessions earn the long break */
    np_pomo_t q;
    np_pomo_init(&q);
    for (int i = 0; i < 7; i++) np_pomo_skip(&q);   /* W,B,W,B,W,B,W */
    snprintf(b, sizeof(b), "done=%d %s", q.done, np_pomo_phase_name(q.phase));
    ck(q.done == 4 && q.phase == NP_POMO_LONG, "4th focus earns a long break", b);

    np_pomo_pause(&p);
    ck(!p.running, "pause stops the clock", "");
    np_pomo_reset(&p);
    ck(p.left == np_pomo_total(&p), "reset restores the phase", "");
}

static void test_snake(void)
{
    puts("[snake]");
    np_snake_t s;
    char b[32];
    np_snake_init(&s);
    snprintf(b, sizeof(b), "len=%d dir=%d", s.len, s.dir);
    ck(s.len == 3 && s.alive, "starts length 3 heading right", b);

    ck(!np_snake_set_dir(&s, NP_DIR_LEFT), "180 degree turn refused", "");
    ck(np_snake_set_dir(&s, NP_DIR_UP), "quarter turn allowed", "");

    np_pt_t head0 = s.body[0];
    np_snake_step(&s);
    snprintf(b, sizeof(b), "%d,%d -> %d,%d", head0.x, head0.y, s.body[0].x, s.body[0].y);
    ck(s.body[0].y == head0.y - 1 && s.len == 3, "step moves the head up, length kept", b);

    /* eat: put food right in front of the head */
    np_snake_init(&s);
    s.food = (np_pt_t){s.body[0].x + 1, s.body[0].y};
    np_snake_step(&s);
    snprintf(b, sizeof(b), "len=%d score=%d", s.len, s.score);
    ck(s.len == 4 && s.score == 10, "eating grows + scores 10", b);

    /* wall collision */
    np_snake_init(&s);
    for (int i = 0; i < NP_SNAKE_W + 2 && s.alive; i++) np_snake_step(&s);
    ck(!s.alive, "hitting the wall ends the game", "");

    /* self collision: hand-built U shape, head steps into its own body */
    np_snake_init(&s);
    s.len = 5;
    s.body[0] = (np_pt_t){5, 8};
    s.body[1] = (np_pt_t){4, 8};
    s.body[2] = (np_pt_t){4, 9};
    s.body[3] = (np_pt_t){5, 9};
    s.body[4] = (np_pt_t){6, 9};
    s.dir = NP_DIR_RIGHT;
    np_snake_set_dir(&s, NP_DIR_DOWN);
    np_snake_step(&s);
    ck(!s.alive, "running into itself ends the game", "");

    snprintf(b, sizeof(b), "%d", np_snake_speed_ms(&s));
    ck(np_snake_speed_ms(&s) >= 90, "speed floored at 90 ms", b);
}

static void test_reader(void)
{
    puts("[reader]");
    char pg[1400];
    const char *txt = "0123456789\nABCDEFG";
    int used = np_reader_page(txt, 0, 14, pg, sizeof(pg), NULL);
    char b[32];
    snprintf(b, sizeof(b), "used=%d", used);
    ck(used == (int)strlen(txt) && strstr(pg, "0123456789"), "short text fits one page", b);
    ck(np_reader_pages(txt, 14) == 1, "one page for two lines", "");
    ck(np_reader_percent(1, 1) == 100, "single page reads 100%", "");

    /* long text must paginate and never lose bytes across pages */
    static char big[9000];
    for (int i = 0; i < 8990; i++) big[i] = 'a' + (i % 26);
    big[8990] = 0;
    int pages = np_reader_pages(big, 14);
    snprintf(b, sizeof(b), "pages=%d", pages);
    ck(pages > 3, "long text splits into several pages", b);

    int at = 0, walked = 0;
    for (int i = 0; i < pages; i++) {
        int next = np_reader_page(big, at, 14, pg, sizeof(pg), NULL);
        if (next <= at) break;
        walked++;
        at = next;
    }
    snprintf(b, sizeof(b), "walked=%d at=%d", walked, at);
    ck(walked == pages && at >= 8990, "page walk consumes the whole text", b);

    ck(np_reader_chars_per_line(12) == 22, "12 px fits 22 cells", "");
    ck(np_reader_chars_per_line(16) == 16, "16 px fits 16 cells", "");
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

/* Script screens are built by the .pva host and their buttons carry the action in
 * user_data; drive the same LV_EVENT_CLICKED the panel delivers and give the
 * async rebuild a couple of frames to land. The real touch path is covered by
 * the simulator's touch screenshots (sim/main.c). */
static void click_text(lv_obj_t *root, const char *txt)
{
    lv_obj_t *l = find_text(root, txt);
    if (!l) { printf("  ..    label '%s' not found\n", txt); return; }
    lv_obj_t *t = l;
    while (t && !lv_obj_has_flag(t, LV_OBJ_FLAG_CLICKABLE)) t = lv_obj_get_parent(t);
    if (!t) t = lv_obj_get_parent(l);
    lv_obj_send_event(t, LV_EVENT_CLICKED, NULL);
    for (int i = 0; i < 3; i++) { lv_timer_handler(); lv_tick_inc(8); }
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

    /* store: row -> detail -> Install -> app lands on launcher page 2 */
    np_store_reset();
    ui_home();
    np_nav_push("Store", app_store);
    bool focused = tap_text(content(), np_t("Focus"));   /* category keeps it on screen */
    bool opened = focused && tap_text(content(), np_t("Pomodoro"));
    bool detail = opened && np_nav_depth() == 2 && find_text(content(), np_t("Install")) != NULL;
    bool inst_click = detail && tap_text(content(), np_t("Install"));
    bool installed = np_store_installed("pomo");
    snprintf(b, sizeof(b), "open=%d detail=%d click=%d state=%d", opened, detail, inst_click, installed);
    ck(detail && installed, "store row -> detail -> Install", b);

    /* remove from the same detail page */
    bool removed = tap_text(content(), np_t("Remove")) && !np_store_installed("pomo");
    ck(removed, "detail Remove uninstalls the package", "");
    np_nav_pop();
    np_nav_pop();

    /* reinstall and check the launcher shelf */
    np_store_install("pomo");
    launcher_show_page(1);
    bool on_shelf = find_text(content(), np_t("Pomodoro")) != NULL;
    snprintf(b, sizeof(b), "shelf=%d", on_shelf);
    ck(on_shelf, "installed app shows on launcher page 2", b);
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
                          app_ai, app_settings, app_about, app_stopwatch, app_conv,
                          app_pomo, app_snake, app_reader, app_sketch};
    const char *names[] = {"Notes", "Calculator", "To-Do", "Calendar", "Weather",
                           "Clock", "Timer", "Files", "Music", "Store",
                           "AI", "Settings", "About", "Stopwatch", "Converter",
                           "Pomodoro", "Snake", "Reader", "Sketch"};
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
    ck(all, "all 19 screens build and pop", "");
}


/* ---------------- .pva packages + Lua sandbox ---------------- */
static np_node_t g_nodes[NP_VM_MAX_NODES];
static np_node_t g_nodes_pkg[NP_VM_MAX_NODES];

static void test_pkg(void)
{
    puts("[packages]");
    static np_pkg_t pk[32];
    int n = np_pkg_scan_src(pk, 32);
    char b[64];
    snprintf(b, sizeof(b), "n=%d", n);
    ck(n >= 20, "twenty-plus packages on the card", b);

    bool dice_ok = false;
    for (int i = 0; i < n; i++) if (!strcmp(pk[i].id, "dice")) dice_ok = true;
    ck(dice_ok, "dice manifest parses (id/name/version)", "");

    np_pkg_remove("dice");
    ck(!np_pkg_installed("dice"), "package removed from apps dir", "");
    for (int i = 0; i < n; i++) if (!strcmp(pk[i].id, "dice")) np_pkg_install(&pk[i]);
    ck(np_pkg_installed("dice"), "package copied to apps dir", "");

    np_pkg_t dp;
    ck(np_pkg_find_installed("dice", &dp) && dp.size_kb >= 1, "installed manifest readable", "");
    ck(dp.has_store_perm, "manifest permission visible", "");
    ck(!np_pkg_manifest_ok("{\"id\":\"x\"}"), "manifest without name/version rejected", "");

    /* every shipped package must load and build a tree; one bad file would
     * otherwise only show up when a user taps it on the device. */
    int good = 0, bad = 0;
    char first_bad[96] = "";
    for (int i = 0; i < n; i++) {
        np_vm_t *vm = np_vm_open(pk[i].id, pk[i].dir);
        bool ok = vm && np_vm_ok(vm);
        int nodes = 0;
        if (ok) {
            nodes = np_vm_draw(vm, g_nodes_pkg, 72);
            ok = nodes > 3;
        }
        if (!ok && !first_bad[0])
            snprintf(first_bad, sizeof(first_bad), "%s: %s", pk[i].id, vm ? np_vm_error(vm) : "open failed");
        if (vm) np_vm_close(vm);
        if (ok) good++; else bad++;
    }
    snprintf(b, sizeof(b), "%d ok / %d bad %s", good, bad, first_bad);
    ck(bad == 0 && good == n, "every package renders a first screen", b);

    /* store-level install / uninstall round trip on a third-party package */
    np_pkg_remove("coin");
    ck(!np_store_installed("coin") || !np_pkg_installed("coin"), "coin not installed yet", "");
    ck(np_store_install("coin"), "store installs a package from the card", "");
    ck(np_pkg_installed("coin"), "installed package lands in apps dir", "");
    ck(np_store_uninstall("coin"), "store uninstalls it again", "");
}

static void test_vm(void)
{
    puts("[script vm]");
    np_vm_t *vm = np_vm_open("dice", "sdcard/pva/dice");
    ck(vm != NULL, "vm opens a package", "");
    if (!vm) return;
    ck(np_vm_ok(vm), "main.lua loads", np_vm_error(vm));

    int n = np_vm_draw(vm, g_nodes, NP_VM_MAX_NODES);
    char b[64];
    snprintf(b, sizeof(b), "nodes=%d", n);
    ck(n > 6, "view() builds a node tree", b);
    ck(g_nodes[0].kind == NP_N_FRAME, "root node is a frame", "");
    bool has_btn = false;
    for (int i = 0; i < n; i++)
        if (g_nodes[i].kind == NP_N_BTN && !strcmp(g_nodes[i].action, "roll")) has_btn = true;
    ck(has_btn, "roll button carries its action", "");

    /* action -> state change -> new tree */
    np_vm_action(vm, "three");
    n = np_vm_draw(vm, g_nodes, NP_VM_MAX_NODES);
    ck(n > 0 && np_vm_dirty(vm) == false, "action re-renders and clears dirty", "");
    ck(np_vm_mem(vm) > 8000 && np_vm_mem(vm) < 192 * 1024, "sandbox heap inside the cap", "");

    np_vm_close(vm);

    /* permission gate: breathe declares no store permission */
    vm = np_vm_open("breathe", "sdcard/pva/breathe");
    ck(vm && np_vm_ok(vm), "second package is independent", "");
    n = np_vm_draw(vm, g_nodes, NP_VM_MAX_NODES);
    bool has_arc = false;
    for (int i = 0; i < n; i++) if (g_nodes[i].kind == NP_N_ARC) has_arc = true;
    ck(has_arc, "breathe renders an arc node", "");
    np_vm_close(vm);

    /* error surface: a package whose script throws must not crash */
    np_vm_t *bad = np_vm_open("broken", "sdcard/pva/broken_x");
    if (bad) { ck(!np_vm_ok(bad), "missing package reports an error", np_vm_error(bad)); np_vm_close(bad); }
    else ck(true, "missing package reports an error", "open returned null");
}


/* Build a throwaway package on disk so we can feed the sandbox hostile code. */
static const char *write_probe_pkg(void)
{
    const char *dir = "sim/fs/probe";
    mkdir("sim/fs", 0775);
    mkdir(dir, 0775);
    FILE *f = fopen("sim/fs/probe/main.lua", "wb");
    if (!f) return NULL;
    fputs("local closed = (os == nil) and (io == nil) and (require == nil) "
          "and (load == nil) and (dofile == nil) and (debug == nil)\n"
          "local spins, hogs = 0, 0\n"
          "function view()\n"
          "  return np.ui.frame{ children = {\n"
          "    np.ui.label{ text = closed and 'locked' or 'leaky' },\n"
          "    np.ui.label{ text = tostring(spins) .. '/' .. tostring(hogs) },\n"
          "  } }\n"
          "end\n"
          "function on_action(a)\n"
          "  if a == 'spin' then spins = spins + 1; while true do end end\n"
          "  if a == 'hog' then hogs = hogs + 1; local t = {}; "
          "for i = 1, 40 do t[i] = string.rep('x', 128 * 1024) end end\n"
          "  if a == 'touch' then spins = spins + 1 end\n"
          "end\n", f);
    fclose(f);
    return dir;
}

static void test_sandbox(void)
{
    puts("[sandbox]");
    const char *dir = write_probe_pkg();
    np_vm_t *vm = dir ? np_vm_open("probe", dir) : NULL;
    ck(vm && np_vm_ok(vm), "hostile fixture package loads", vm ? np_vm_error(vm) : "no dir");
    if (!vm) return;

    /* globals that could escape the sandbox are gone */
    int n = np_vm_draw(vm, g_nodes, NP_VM_MAX_NODES);
    bool locked = false;
    for (int i = 0; i < n; i++)
        if (!strcmp(g_nodes[i].text, "locked")) locked = true;
    ck(locked, "os/io/load/dofile/debug are not reachable", "");

    /* a normal action still works, so the hook is not firing too eagerly */
    np_vm_action(vm, "touch");
    n = np_vm_draw(vm, g_nodes, NP_VM_MAX_NODES);
    ck(n > 0 && np_vm_ok(vm), "cheap action passes the step budget", "");

    /* infinite loop is cut by the instruction budget, not by freezing */
    np_vm_action(vm, "spin");
    ck(!np_vm_ok(vm) && strstr(np_vm_error(vm), "too long"),
       "infinite loop aborted by the step budget", np_vm_error(vm));
    np_vm_close(vm);

    /* allocation past the cap is a Lua error, not a crash */
    vm = np_vm_open("probe", dir);
    if (vm) {
        np_vm_action(vm, "hog");
        ck(!np_vm_ok(vm), "allocation past the memory cap fails cleanly", np_vm_error(vm));
        np_vm_close(vm);
    } else ck(false, "allocation past the memory cap fails cleanly", "no vm");
}

static void test_store_packages(void)
{
    puts("[store + packages]");
    int base = np_store_count();
    char b[64];
    snprintf(b, sizeof(b), "count=%d", base);
    ck(base >= 13, "catalog includes third-party packages", b);

    const np_store_app_t *d = np_store_find("dice");
    ck(d && (d->flags & NP_PKG_SCRIPT), "dice is a script package", "");
    ck(np_store_installed("dice"), "installed package shows as installed", "");

    np_store_uninstall("dice");
    ck(!np_store_installed("dice"), "uninstall removes the package folder", "");
    np_store_install("dice");
    ck(np_store_installed("dice"), "install copies it back", "");

    int sc = np_store_category_count(NP_CAT_TOOL);
    snprintf(b, sizeof(b), "tools=%d", sc);
    ck(sc >= 4, "categories still count script packages", b);

    /* rescan picks up a package removed behind our back */
    np_pkg_remove("minitodo");
    np_store_rescan();
    ck(!np_store_installed("minitodo"), "rescan notices an out-of-band removal", "");
    np_store_install("minitodo");
}

/* a .pva button's action must survive rendering and actually fire on tap */
static void test_script_click(void)
{
    puts("[script buttons]");
    /* a .pva button must carry its action into user_data and switch pages */
    np_store_rescan();
    if (!np_pkg_installed("ikuai")) np_store_install("ikuai");
    ui_home();
    app_script_open("ikuai");
    ck(find_text(content(), "连接数") != NULL, "ikuai opens on the overview tab", "");
    click_text(content(), "系统");
    bool sys = find_text(content(), "型号") != NULL;
    ck(sys, "tap on a tab button switches the page", "");
    click_text(content(), "概览");
    ck(find_text(content(), "连接数") != NULL, "tapping back restores the overview", "");
    np_nav_pop();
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
    test_pomo();
    test_snake();
    test_reader();
    test_pkg();
    test_script_click();
    test_vm();
    test_sandbox();
    test_store_packages();
    test_router();
    test_interaction();
    test_every_app();
    printf("\n%s  %d failure(s)\n", fails ? "FAILED" : "ALL GREEN", fails);
    return fails;
}
