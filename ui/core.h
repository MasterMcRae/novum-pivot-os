/**
 * Novum Pivot OS — pure logic cores.
 * No LVGL object here except the store's builder lookup: everything in this
 * header is testable from a plain C test binary.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

/* ---------------- calculator ---------------- */
typedef struct {
    char   disp[24];
    double acc;
    char   op;      /* 0, '+', '-', 'x', '/' */
    bool   fresh;   /* next digit starts a new entry */
    bool   error;
} np_calc_t;

void np_calc_init(np_calc_t *c);
void np_calc_press(np_calc_t *c, const char *key);

/* ---------------- unit converter ---------------- */
enum { NP_CAT_LEN = 0, NP_CAT_MASS, NP_CAT_TEMP, NP_CAT_COUNT };

int         np_conv_units(int cat);
const char *np_conv_unit_name(int cat, int idx);
double      np_conv_apply(int cat, int from, int to, double v);

/* ---------------- to-do ---------------- */
#define NP_TODO_MAX 12
typedef struct { char text[40]; bool done; } np_todo_item_t;
typedef struct { np_todo_item_t it[NP_TODO_MAX]; int n; } np_todo_t;

void np_todo_init(np_todo_t *t);
int  np_todo_add(np_todo_t *t, const char *txt);
void np_todo_toggle(np_todo_t *t, int i);
int  np_todo_left(const np_todo_t *t);

/* ---------------- store ---------------- */
enum { NP_CAT_ALL = 0, NP_CAT_FOCUS, NP_CAT_TOOL, NP_CAT_GAME, NP_CAT_SYSTEM, NP_CAT_N };
enum { NP_PKG_BUILTIN = 1u << 0, NP_PKG_UPDATE = 1u << 1, NP_PKG_SCRIPT = 1u << 2 };

typedef struct {
    const char *id;
    const char *name;      /* English original, translated by np_t() in the UI */
    const char *version;
    int         category;  /* NP_CAT_* */
    int         size_kb;
    int         icon;
    const char *desc;
    unsigned char flags;
    bool        installed;
} np_store_app_t;

int                  np_store_count(void);
const np_store_app_t *np_store_at(int i);
const np_store_app_t *np_store_find(const char *id);
int                  np_store_index(const char *id);
bool                 np_store_install(const char *id);
bool                 np_store_uninstall(const char *id);
bool                 np_store_toggle(const char *id);
bool                 np_store_installed(const char *id);
int                  np_store_installed_count(void);   /* non-builtin only */
int                  np_store_total_installed(void);   /* builtin + user */
int                  np_store_user_count(void);        /* installable total */
int                  np_store_collect_installed(const np_store_app_t **out, int max);
int                  np_store_category_count(int category);
const np_store_app_t *np_store_category_at(int category, int i);
int                  np_store_disk_kb(void);
void                 np_store_reset(void);             /* tests / factory reset */
void                 np_store_rescan(void);            /* after a package install/remove */

/* state persistence: comma separated ids of installed user packages */
int  np_store_export(char *buf, size_t n);
int  np_store_import(const char *csv);

/* .pva manifest helpers (flat JSON, no allocator) */
bool np_store_manifest_valid(const char *json);
bool np_store_manifest_get(const char *json, const char *key, char *out, size_t n);

/* ---------------- pomodoro ---------------- */
enum { NP_POMO_WORK = 0, NP_POMO_SHORT, NP_POMO_LONG };
typedef struct {
    int  phase;
    int  work_s, short_s, long_s;
    int  left;        /* seconds left in this phase */
    int  done;        /* finished focus sessions */
    bool running;
} np_pomo_t;

void        np_pomo_init(np_pomo_t *p);
void        np_pomo_start(np_pomo_t *p);
void        np_pomo_pause(np_pomo_t *p);
void        np_pomo_toggle(np_pomo_t *p);
void        np_pomo_reset(np_pomo_t *p);
void        np_pomo_skip(np_pomo_t *p);
bool        np_pomo_tick(np_pomo_t *p);       /* call once a second while running */
int         np_pomo_total(const np_pomo_t *p);
const char *np_pomo_phase_name(int phase);
void        np_pomo_clock(char *out, size_t n, int sec);

/* ---------------- snake ---------------- */
#define NP_SNAKE_W    16
#define NP_SNAKE_H    18
#define NP_SNAKE_MAX  (NP_SNAKE_W * NP_SNAKE_H)
enum { NP_DIR_UP = 0, NP_DIR_RIGHT, NP_DIR_DOWN, NP_DIR_LEFT };

typedef struct { int x, y; } np_pt_t;
typedef struct {
    np_pt_t body[NP_SNAKE_MAX];
    int     len;
    np_pt_t food;
    int     dir;
    int     score, eaten;
    bool    alive;
} np_snake_t;

void np_snake_init(np_snake_t *s);
bool np_snake_set_dir(np_snake_t *s, int dir);
bool np_snake_step(np_snake_t *s);
bool np_snake_occupied(const np_snake_t *s, int x, int y);
int  np_snake_speed_ms(const np_snake_t *s);

/* ---------------- reader ---------------- */
int np_reader_chars_per_line(int font_px);
int np_reader_lines_per_page(void);
int np_reader_page(const char *text, int from, int font_px, char *out, size_t n, int *used_lines);
int np_reader_pages(const char *text, int font_px);
int np_reader_percent(int page, int pages);

/* ---------------- clock ---------------- */
void np_time_hhmm(char *out, size_t n);
void np_time_date(char *out, size_t n);       /* WED / 24 DEC 2026 */
void np_time_ymd(int *y, int *m, int *d);
void np_time_override(int y, int m, int d);   /* deterministic tests/screenshots */

/* ---------------- calendar math ---------------- */
int np_cal_days(int y, int m);          /* days in month, leap years included */
int np_cal_first_wd(int y, int m);      /* weekday of the 1st, 0 = Monday */
