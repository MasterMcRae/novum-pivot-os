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
typedef struct {
    const char *id;
    const char *name;
    const char *sub;
    int         icon;
    bool        builtin;    /* ships with the system, always openable */
    bool        installed;  /* state for non-builtin packages */
} np_store_app_t;

int                  np_store_count(void);
const np_store_app_t *np_store_at(int i);
bool                 np_store_install(const char *id);
bool                 np_store_installed(const char *id);
int                  np_store_installed_count(void);   /* non-builtin only */
void                 np_store_reset(void);             /* tests */

/* ---------------- clock ---------------- */
void np_time_hhmm(char *out, size_t n);
void np_time_date(char *out, size_t n);       /* WED / 24 DEC 2026 */
void np_time_ymd(int *y, int *m, int *d);
void np_time_override(int y, int m, int d);   /* deterministic tests/screenshots */

/* ---------------- calendar math ---------------- */
int np_cal_days(int y, int m);          /* days in month, leap years included */
int np_cal_first_wd(int y, int m);      /* weekday of the 1st, 0 = Monday */
