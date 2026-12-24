#include "../core.h"
#include <string.h>

typedef struct { const char *name; double factor; } unit_t;

/* factor = how many base units one of this unit is */
static const unit_t LEN[] = {
    {"m", 1.0}, {"km", 1000.0}, {"cm", 0.01}, {"mm", 0.001},
    {"in", 0.0254}, {"ft", 0.3048}, {"mi", 1609.344},
};
static const unit_t MASS[] = {
    {"kg", 1.0}, {"g", 0.001}, {"t", 1000.0},
    {"lb", 0.45359237}, {"oz", 0.028349523125}, {"jin", 0.5},
};
static const unit_t TEMP[] = {
    {"C", 1.0}, {"F", 1.0}, {"K", 1.0},
};

static const unit_t *table(int cat, int *n)
{
    switch (cat) {
    case NP_CAT_LEN:  *n = (int)(sizeof(LEN) / sizeof(LEN[0]));  return LEN;
    case NP_CAT_MASS: *n = (int)(sizeof(MASS) / sizeof(MASS[0])); return MASS;
    default:          *n = (int)(sizeof(TEMP) / sizeof(TEMP[0])); return TEMP;
    }
}

int np_conv_units(int cat)
{
    int n = 0; table(cat, &n); return n;
}

const char *np_conv_unit_name(int cat, int idx)
{
    int n = 0;
    const unit_t *t = table(cat, &n);
    if (idx < 0 || idx >= n) return "?";
    return t[idx].name;
}

double np_conv_apply(int cat, int from, int to, double v)
{
    int n = 0;
    const unit_t *t = table(cat, &n);
    if (from < 0 || from >= n || to < 0 || to >= n) return 0;

    if (cat == NP_CAT_TEMP) {
        double kelvin = (from == 0) ? v + 273.15 : (from == 1 ? (v - 32.0) * 5.0 / 9.0 + 273.15 : v);
        if (to == 0) return kelvin - 273.15;
        if (to == 1) return (kelvin - 273.15) * 9.0 / 5.0 + 32.0;
        return kelvin;
    }
    return v * t[from].factor / t[to].factor;
}
