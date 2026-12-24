#include "../core.h"
#include "ui_theme.h"
#include <string.h>

static np_store_app_t CAT[] = {
    {"calc",      "Calculator",     "System / 24 KB",   NP_ICON_CALC,      true,  true},
    {"notes",     "Notes",          "System / 31 KB",   NP_ICON_NOTE,      true,  true},
    {"wx",        "Weather",        "System / 40 KB",   NP_ICON_WEATHER,   true,  true},
    {"stopwatch", "Stopwatch",      "Utility / 18 KB",  NP_ICON_STOPWATCH, false, false},
    {"conv",      "Unit converter", "Utility / 22 KB",  NP_ICON_CONVERT,   false, false},
};
static bool s_ready;

static void ensure(void)
{
    if (s_ready) return;
    for (size_t i = 0; i < sizeof(CAT) / sizeof(CAT[0]); i++)
        CAT[i].installed = CAT[i].builtin;
    s_ready = true;
}

void np_store_reset(void)
{
    s_ready = false;
    ensure();
}

int np_store_count(void) { return (int)(sizeof(CAT) / sizeof(CAT[0])); }

const np_store_app_t *np_store_at(int i)
{
    ensure();
    if (i < 0 || i >= np_store_count()) return 0;
    return &CAT[i];
}

bool np_store_install(const char *id)
{
    ensure();
    for (int i = 0; i < np_store_count(); i++)
        if (!strcmp(CAT[i].id, id)) { CAT[i].installed = true; return true; }
    return false;
}

bool np_store_installed(const char *id)
{
    ensure();
    for (int i = 0; i < np_store_count(); i++)
        if (!strcmp(CAT[i].id, id)) return CAT[i].installed;
    return false;
}

int np_store_installed_count(void)
{
    ensure();
    int n = 0;
    for (int i = 0; i < np_store_count(); i++)
        if (!CAT[i].builtin && CAT[i].installed) n++;
    return n;
}
