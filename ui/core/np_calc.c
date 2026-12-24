#include "../core.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void np_calc_init(np_calc_t *c)
{
    memset(c, 0, sizeof(*c));
    strcpy(c->disp, "0");
    c->fresh = true;
}

static void fmt(np_calc_t *c, double v)
{
    if (v != v || v >= 1e12 || v <= -1e12) {   /* NaN / overflow */
        strcpy(c->disp, "Error");
        c->error = true;
        return;
    }
    snprintf(c->disp, sizeof(c->disp), "%.10g", v);
    if (!strcmp(c->disp, "-0")) strcpy(c->disp, "0");
}

static void fail(np_calc_t *c)
{
    strcpy(c->disp, "Error");
    c->error = true;
    c->acc = 0;
    c->op = 0;
    c->fresh = true;
}

static void apply(np_calc_t *c, double v)
{
    switch (c->op) {
    case '+': c->acc += v; break;
    case '-': c->acc -= v; break;
    case 'x': c->acc *= v; break;
    case '/':
        if (v == 0) { fail(c); return; }
        c->acc /= v;
        break;
    default: c->acc = v; break;
    }
    fmt(c, c->acc);
}

void np_calc_press(np_calc_t *c, const char *k)
{
    if (!k || !k[0]) return;

    if (!strcmp(k, "C")) { np_calc_init(c); return; }
    if (c->error) np_calc_init(c);           /* first key after an error resets */

    if (k[0] >= '0' && k[0] <= '9' && !k[1]) {
        if (c->fresh) { strcpy(c->disp, "0"); c->fresh = false; }
        if (!strcmp(c->disp, "0")) c->disp[0] = 0;
        size_t n = strlen(c->disp);
        if (n >= 11) return;
        c->disp[n] = k[0];
        c->disp[n + 1] = 0;
        return;
    }

    if (!strcmp(k, ".")) {
        if (c->fresh) { strcpy(c->disp, "0."); c->fresh = false; return; }
        if (!strchr(c->disp, '.') && strlen(c->disp) < 11) strcat(c->disp, ".");
        return;
    }

    if (!strcmp(k, "DEL")) {
        if (c->fresh) return;
        size_t n = strlen(c->disp);
        if (n > 0) c->disp[n - 1] = 0;
        if (!c->disp[0]) { strcpy(c->disp, "0"); c->fresh = true; }
        return;
    }

    if (!strcmp(k, "+/-")) {
        if (!strcmp(c->disp, "0")) return;
        double v = atof(c->disp);
        fmt(c, -v);
        return;
    }

    if (!strcmp(k, "%")) {
        double v = atof(c->disp) / 100.0;
        fmt(c, v);
        c->fresh = true;
        return;
    }

    if (!strcmp(k, "+") || !strcmp(k, "-") || !strcmp(k, "x") || !strcmp(k, "/")) {
        double v = atof(c->disp);
        if (c->op && !c->fresh) {
            apply(c, v);
            if (c->error) return;
        } else {
            c->acc = v;
        }
        c->op = k[0];
        c->fresh = true;
        return;
    }

    if (!strcmp(k, "=")) {
        if (!c->op) { c->fresh = true; return; }
        double v = c->fresh ? c->acc : atof(c->disp);
        apply(c, v);
        c->op = 0;
        c->fresh = true;
        return;
    }
}
