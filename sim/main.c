/**
 * Host simulator: renders the Novum Pivot OS UI at 320 x 480 with LVGL,
 * dumps one BMP per screen and runs the self-check.
 *
 * build:  ./sim/build.sh [path-to-lvgl]
 * shots:  ./sim/out/np_sim shots
 * test:   ./sim/out/np_sim --test
 */
#include "lvgl.h"
#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include "core/np_pkg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define W 320
#define H 480

static uint32_t fb[W * H];
static uint32_t t0;

static uint32_t tick_cb(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint32_t now = (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
    if (!t0) t0 = now;
    return now - t0;
}

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    LV_UNUSED(a);
    LV_UNUSED(px);
    lv_display_flush_ready(d);
}

static void pump(int frames)
{
    for (int i = 0; i < frames; i++) {
        lv_timer_handler();
        lv_tick_inc(8);
    }
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(NULL);
}


/* 找到文字为 txt 的 label，再点它的父控件（脚本页的按钮）——用来在截图里切 tab */
static bool tap_label(lv_obj_t *o, const char *txt)
{
    uint32_t n = lv_obj_get_child_count(o);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *c = lv_obj_get_child(o, i);
        if (lv_obj_check_type(c, &lv_label_class) && !strcmp(lv_label_get_text(c), txt)) {
            lv_obj_t *t = lv_obj_get_parent(c);
            if (!t) return false;
            lv_obj_send_event(t, LV_EVENT_CLICKED, NULL);
            return true;
        }
        if (tap_label(c, txt)) return true;
    }
    return false;
}

/* --- synthetic touch: the same path a finger takes on the panel --- */
static lv_point_t s_pt;
static bool s_down;
static lv_indev_t *s_indev;

static void indev_read(lv_indev_t *i, lv_indev_data_t *d)
{
    (void)i;
    d->point = s_pt;
    d->state = s_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void touch_at(int x, int y)
{
    if (!s_indev) {
        s_indev = lv_indev_create();
        lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(s_indev, indev_read);
        lv_indev_set_display(s_indev, lv_display_get_default());
    }
    s_pt.x = x; s_pt.y = y;
    lv_timer_t *rt = lv_indev_get_read_timer(s_indev);
    s_down = true;
    lv_timer_ready(rt);
    pump(2);
    s_down = false;
    lv_timer_ready(rt);
    pump(3);
}

/* centre of the first label whose text matches, then a real touch there */
static bool touch_label(lv_obj_t *o, const char *txt)
{
    uint32_t n = lv_obj_get_child_count(o);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *c = lv_obj_get_child(o, i);
        if (lv_obj_check_type(c, &lv_label_class) && !strcmp(lv_label_get_text(c), txt)) {
            lv_area_t a;
            lv_obj_get_coords(c, &a);
            touch_at((a.x1 + a.x2) / 2, (a.y1 + a.y2) / 2);
            return true;
        }
        if (touch_label(c, txt)) return true;
    }
    return false;
}

static void save_bmp(const char *dir, const char *name)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.bmp", dir, name);

    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return; }

    const int row = (W * 3 + 3) & ~3;
    const int size = row * H;
    unsigned char hdr[54] = { 'B', 'M' };
    int file = 54 + size;
    memcpy(hdr + 2, &file, 4);
    int off = 54; memcpy(hdr + 10, &off, 4);
    int ihs = 40; memcpy(hdr + 14, &ihs, 4);
    int w = W, h = H; memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &h, 4);
    short planes = 1, bpp = 24;
    memcpy(hdr + 26, &planes, 2); memcpy(hdr + 28, &bpp, 2);
    memcpy(hdr + 34, &size, 4);
    fwrite(hdr, 1, 54, f);

    unsigned char *line = calloc(1, row);
    for (int y = H - 1; y >= 0; y--) {
        for (int x = 0; x < W; x++) {
            uint32_t px = fb[y * W + x];
            line[x * 3 + 0] = (px >> 0) & 0xFF;
            line[x * 3 + 1] = (px >> 8) & 0xFF;
            line[x * 3 + 2] = (px >> 16) & 0xFF;
        }
        fwrite(line, 1, row, f);
    }
    free(line);
    fclose(f);
    printf("  %s\n", path);
}

typedef struct { const char *name; const char *title; np_screen_fn fn; } shot_t;

static const shot_t SHOTS[] = {
    {"02_notes",      "Notes",        app_notes},
    {"03_calculator", "Calculator",   app_calc},
    {"04_todo",       "To-Do",        app_todo},
    {"05_calendar",   "Calendar",     app_calendar},
    {"06_timer",      "Timer",        app_timer},
    {"07_stopwatch",  "Stopwatch",    app_stopwatch},
    {"08_converter",  "Converter",    app_conv},
    {"09_store",      "Store",        app_store},
    {"10_settings",   "Settings",     app_settings},
    {"11_weather",    "Weather",      app_weather},
    {"12_clock",      "Clock",        app_clock},
    {"13_files",      "Files",        app_files},
    {"14_music",      "Music",        app_music},
    {"15_ai",         "Ask Novum",    app_ai},
    {"16_about",      "About device", app_about},
    {"20_pomodoro",   "Pomodoro",     app_pomo},
    {"21_snake",      "Snake",        app_snake},
    {"22_reader",     "Reader",       app_reader},
    {"23_sketch",     "Sketch",       app_sketch},
    {"24_store_detail", "Pomodoro",   app_store_detail},
};

int main(int argc, char **argv)
{
    const char *out = (argc > 1 && strcmp(argv[1], "--test")) ? argv[1] : "shots";

    lv_init();
    lv_tick_set_cb(tick_cb);

    lv_display_t *d = lv_display_create(W, H);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_flush_cb(d, flush_cb);
    lv_display_set_buffers(d, fb, NULL, sizeof(fb), LV_DISPLAY_RENDER_MODE_DIRECT);

    np_time_override(2026, 12, 24);
    ui_init();
    pump(10);

    if (argc > 1 && !strcmp(argv[1], "--test")) {
        int fails = np_selftest();
        return fails ? 1 : 0;
    }

    save_bmp(out, "01_launcher");
    launcher_show_page(1);
    pump(8);
    save_bmp(out, "01b_launcher_page2");
    launcher_show_page(0);
    pump(8);

    for (size_t i = 0; i < sizeof(SHOTS) / sizeof(SHOTS[0]); i++) {
        ui_home();
        pump(4);
        if (SHOTS[i].fn == app_store_detail) app_store_detail_for("pomo");
        np_nav_push(SHOTS[i].title, SHOTS[i].fn);
        pump(12);
        save_bmp(out, SHOTS[i].name);
    }

    /* light theme pass */
    np_theme_set(true);
    ui_rebuild();
    ui_home();
    pump(10);
    save_bmp(out, "17_launcher_light");
    np_nav_push("Settings", app_settings);
    pump(10);
    save_bmp(out, "18_settings_light");
    np_nav_pop();
    np_theme_set(false);
    ui_rebuild();
    pump(6);

    /* english pass — the same screens in the second language */
    np_lang_set(NP_LANG_EN);
    ui_rebuild();
    ui_home();
    pump(10);
    save_bmp(out, "25_launcher_en");
    np_nav_push("Settings", app_settings);
    pump(10);
    save_bmp(out, "26_settings_en");
    np_nav_pop();
    np_nav_push("Store", app_store);
    pump(10);
    save_bmp(out, "27_store_en");
    np_nav_pop();
    ui_home();
    pump(4);
    np_nav_push("Store", app_store);
    pump(8);
    {
        lv_obj_t *ct = lv_obj_get_child(lv_screen_active(), 2);
        lv_obj_scroll_to_y(ct, 210, LV_ANIM_OFF);
        pump(8);
        save_bmp(out, "28_store_scroll");
    }
    np_nav_pop();
    np_lang_set(NP_LANG_ZH);

    /* .pva script packages: install from sdcard/pva, then open each one */
    np_store_install("dice");
    np_store_install("breathe");
    np_store_install("minitodo");
    np_store_rescan();
    {
        static const char *pid[]  = {"dice", "breathe", "minitodo"};
        static const char *pname[] = {"29_pva_dice", "30_pva_breathe", "31_pva_minitodo"};
        for (int i = 0; i < 3; i++) {
            ui_home();
            pump(4);
            app_script_open(pid[i]);
            pump(40);
            save_bmp(out, pname[i]);
            np_nav_pop();
        }
        ui_home();
        pump(4);
        np_nav_push("Store", app_store);
        pump(8);
        lv_obj_t *ct = lv_obj_get_child(lv_screen_active(), 2);
        lv_obj_scroll_to_y(ct, 1200, LV_ANIM_OFF);
        pump(8);
        save_bmp(out, "32_store_scripts");
        np_nav_pop();
    }

    /* every other package on the card: install, open, shoot (the app gallery) */
    {
        static np_pkg_t all[32];
        int npk = np_pkg_scan_src(all, 32);
        printf("[shoot] packages=%d\n", npk);
        for (int i = 0; i < npk; i++) {
            if (!strcmp(all[i].id, "dice") || !strcmp(all[i].id, "breathe") ||
                !strcmp(all[i].id, "minitodo") || !strcmp(all[i].id, "ikuai")) continue;
            np_store_install(all[i].id);
        }
        np_store_rescan();
        int k = 40;
        for (int i = 0; i < npk; i++) {
            if (!strcmp(all[i].id, "dice") || !strcmp(all[i].id, "breathe") ||
                !strcmp(all[i].id, "minitodo") || !strcmp(all[i].id, "ikuai")) continue;
            ui_home();
            pump(4);
            app_script_open(all[i].id);
            pump(30);
            char nm[40];
            snprintf(nm, sizeof(nm), "%d_%s", k++, all[i].id);
            save_bmp(out, nm);
            np_nav_pop();
        }
        /* 商店里的第三方区：滑到底，确认 24 个包全部列出 */
        ui_home();
        pump(4);
        np_nav_push("Store", app_store);
        pump(8);
        lv_obj_t *st = lv_obj_get_child(lv_screen_active(), 2);
        lv_obj_scroll_to_y(st, 100000, LV_ANIM_OFF);
        pump(8);
        save_bmp(out, "60_store_pva");
        np_nav_pop();

        /* 装完 20 个之后：桌面第 2 页与溢出入口 */
        ui_home();
        pump(4);
        launcher_show_page(1);
        pump(8);
        save_bmp(out, "61_launcher_apps");
    }

    /* 爱快仪表：点四个 tab 各拍一张（顺带验证 .pva 按钮点击链路） */
    {
        ui_home();
        pump(4);
        app_script_open("ikuai");
        pump(30);
        save_bmp(out, "65_ikuai_ov");
        static const struct { const char *tab, *nm; } T[] = {
            {"流量", "66_ikuai_flow"}, {"终端", "67_ikuai_clients"}, {"系统", "68_ikuai_system"}
        };
        for (int i = 0; i < 3; i++) {
            touch_label(lv_screen_active(), T[i].tab);
            pump(30);
            save_bmp(out, T[i].nm);
        }
        touch_label(lv_screen_active(), "概览");
        pump(10);
        np_nav_pop();
    }
    /* SD 卡即插即用：抹掉已装应用，验证「卡上有包 → 商店列出 → 点获取安装 → 直接能打开」 */
    {
        system("rm -rf sim/fs/apps && mkdir -p sim/fs/apps");
        np_store_rescan();
        ui_home();
        pump(4);
        np_nav_push("Store", app_store);
        pump(8);
        lv_obj_t *c1 = lv_obj_get_child(lv_screen_active(), 2);
        lv_obj_scroll_to_y(c1, 100000, LV_ANIM_OFF);
        pump(8);
        save_bmp(out, "62_store_cold");
        bool ok = np_store_install("tictactoe");
        printf("[sd] install tictactoe -> %d, installed=%d\n", ok, (int)np_pkg_installed("tictactoe"));
        np_nav_pop();

        ui_home();
        pump(4);
        np_nav_push("Store", app_store);
        pump(8);
        lv_obj_t *c2 = lv_obj_get_child(lv_screen_active(), 2);
        lv_obj_scroll_to_y(c2, 100000, LV_ANIM_OFF);
        pump(8);
        save_bmp(out, "63_store_after_get");
        np_nav_pop();

        ui_home();
        pump(4);
        app_script_open("tictactoe");
        pump(30);
        save_bmp(out, "64_installed_run");
    }



    ui_rebuild();
    ui_home();
    pump(4);

    puts("done");
    return 0;
}
