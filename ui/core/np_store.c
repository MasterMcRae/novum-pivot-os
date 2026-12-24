/**
 * App store catalog (V2).
 *
 * One table is the single source of truth for: the store list, the store detail
 * page, launcher page 2 and the .pva package reader. State (installed / not) is
 * plain data so it can be exported to NVS and re-imported at boot.
 */
#include "../core.h"
#include "ui_theme.h"
#include <string.h>
#include <stdio.h>

/* id · name(en) · version · category · size_kb · icon · desc(en) · flags */
static np_store_app_t CAT[] = {
    {"calc",  "Calculator",     "1.0.0", NP_CAT_SYSTEM, 24, NP_ICON_CALC,
     "Four-function calculator with percent, sign flip and 11-digit entry.", NP_PKG_BUILTIN, false},
    {"notes", "Notes",          "1.0.0", NP_CAT_SYSTEM, 31, NP_ICON_NOTE,
     "Plain-text notes kept in /data/notes, newest first.", NP_PKG_BUILTIN, false},
    {"wx",    "Weather",        "1.0.0", NP_CAT_SYSTEM, 40, NP_ICON_WEATHER,
     "Three-day outlook; sample data until the HTTP fetch service ships.", NP_PKG_BUILTIN, false},
    {"files", "Files",          "1.0.0", NP_CAT_SYSTEM, 26, NP_ICON_FILES,
     "Browse internal flash and microSD mounts, see free space.", NP_PKG_BUILTIN, false},
    {"stopwatch", "Stopwatch",  "1.1.0", NP_CAT_TOOL, 18, NP_ICON_STOPWATCH,
     "Millisecond stopwatch with five rolling laps.", 0, false},
    {"conv",  "Unit converter", "1.2.0", NP_CAT_TOOL, 22, NP_ICON_CONVERT,
     "Length, mass and temperature, live conversion while you type.", 0, false},
    {"pomo",  "Pomodoro",       "1.0.0", NP_CAT_FOCUS, 21, NP_ICON_POMO,
     "25/5 focus cycles with long breaks and a daily completion count.", 0, false},
    {"snake", "Snake",          "1.0.0", NP_CAT_GAME, 19, NP_ICON_GAME,
     "Classic 16x18 grid snake, D-pad or on-screen keys, score in session.", 0, false},
    {"reader","Reader",         "1.0.0", NP_CAT_FOCUS, 28, NP_ICON_BOOK,
     "Paginated plain-text reader for books dropped into /sdcard/books.", 0, false},
    {"sketch","Sketch",         "1.0.0", NP_CAT_TOOL, 17, NP_ICON_SKETCH,
     "Finger sketching on a 320x300 canvas with three ink colours.", 0, false},
};

#define CAT_N ((int)(sizeof(CAT) / sizeof(CAT[0])))

static bool s_ready;

static void ensure(void)
{
    if (s_ready) return;
    for (int i = 0; i < CAT_N; i++)
        CAT[i].installed = (CAT[i].flags & NP_PKG_BUILTIN) != 0;
    s_ready = true;
}

void np_store_reset(void)
{
    for (int i = 0; i < CAT_N; i++) {
        CAT[i].installed = (CAT[i].flags & NP_PKG_BUILTIN) != 0;
        CAT[i].flags &= (uint8_t)~NP_PKG_UPDATE;
    }
    s_ready = true;
}

int np_store_count(void) { return CAT_N; }

const np_store_app_t *np_store_at(int i)
{
    ensure();
    if (i < 0 || i >= CAT_N) return 0;
    return &CAT[i];
}

const np_store_app_t *np_store_find(const char *id)
{
    ensure();
    if (!id) return 0;
    for (int i = 0; i < CAT_N; i++)
        if (!strcmp(CAT[i].id, id)) return &CAT[i];
    return 0;
}

int np_store_index(const char *id)
{
    ensure();
    if (!id) return -1;
    for (int i = 0; i < CAT_N; i++)
        if (!strcmp(CAT[i].id, id)) return i;
    return -1;
}

bool np_store_install(const char *id)
{
    ensure();
    np_store_app_t *a = (np_store_app_t *)np_store_find(id);
    if (!a) return false;
    a->installed = true;
    a->flags &= (uint8_t)~NP_PKG_UPDATE;
    return true;
}

bool np_store_uninstall(const char *id)
{
    ensure();
    np_store_app_t *a = (np_store_app_t *)np_store_find(id);
    if (!a || (a->flags & NP_PKG_BUILTIN)) return false;   /* system apps stay */
    a->installed = false;
    return true;
}

bool np_store_toggle(const char *id)
{
    ensure();
    const np_store_app_t *a = np_store_find(id);
    if (!a) return false;
    return a->installed ? np_store_uninstall(id) : np_store_install(id);
}

bool np_store_installed(const char *id)
{
    ensure();
    const np_store_app_t *a = np_store_find(id);
    return a ? a->installed : false;
}

int np_store_installed_count(void)
{
    ensure();
    int n = 0;
    for (int i = 0; i < CAT_N; i++)
        if (!(CAT[i].flags & NP_PKG_BUILTIN) && CAT[i].installed) n++;
    return n;
}

int np_store_total_installed(void)
{
    ensure();
    int n = 0;
    for (int i = 0; i < CAT_N; i++) if (CAT[i].installed) n++;
    return n;
}

int np_store_user_count(void)
{
    ensure();
    int n = 0;
    for (int i = 0; i < CAT_N; i++)
        if (!(CAT[i].flags & NP_PKG_BUILTIN)) n++;
    return n;
}

/* installed packages, in catalog order — the launcher shelf walks this */
int np_store_collect_installed(const np_store_app_t **out, int max)
{
    ensure();
    int n = 0;
    for (int i = 0; i < CAT_N && n < max; i++)
        if (!(CAT[i].flags & NP_PKG_BUILTIN) && CAT[i].installed) out[n++] = &CAT[i];
    return n;
}

int np_store_category_count(int category)
{
    ensure();
    int n = 0;
    for (int i = 0; i < CAT_N; i++)
        if (category == NP_CAT_ALL || CAT[i].category == category) n++;
    return n;
}

const np_store_app_t *np_store_category_at(int category, int i)
{
    ensure();
    int n = 0;
    for (int k = 0; k < CAT_N; k++) {
        if (category != NP_CAT_ALL && CAT[k].category != category) continue;
        if (n == i) return &CAT[k];
        n++;
    }
    return 0;
}

int np_store_disk_kb(void)
{
    ensure();
    int kb = 0;
    for (int i = 0; i < CAT_N; i++)
        if (CAT[i].installed) kb += CAT[i].size_kb;
    return kb;
}

/* ---------------- state persistence (NVS on device, file in the sim) ------- */
int np_store_export(char *buf, size_t n)
{
    ensure();
    int used = 0;
    for (int i = 0; i < CAT_N; i++) {
        if (CAT[i].flags & NP_PKG_BUILTIN) continue;
        int w = snprintf(buf + used, n > (size_t)used ? n - used : 0, "%s%s",
                         used ? "," : "", CAT[i].installed ? CAT[i].id : "");
        if (w <= 0) continue;
        used += w;
    }
    return used;
}

int np_store_import(const char *csv)
{
    ensure();
    for (int i = 0; i < CAT_N; i++)
        if (!(CAT[i].flags & NP_PKG_BUILTIN)) CAT[i].installed = false;
    if (!csv) return 0;
    int n = 0;
    char id[24];
    while (*csv) {
        size_t k = 0;
        while (*csv && *csv != ',' && k + 1 < sizeof(id)) id[k++] = *csv++;
        id[k] = 0;
        if (*csv == ',') csv++;
        if (k && np_store_install(id)) n++;
    }
    return n;
}

/* ---------------- .pva manifest (subset of JSON, no allocator) ------------ */
/* A .pva is a folder: manifest.json + optional payload. On device the installer
 * reads manifest.json from /sdcard/pva/<name>/ and registers the id it names. */
bool np_store_manifest_valid(const char *json)
{
    if (!json) return false;
    bool id = strstr(json, "\"id\"") != 0, name = strstr(json, "\"name\"") != 0;
    bool ver = strstr(json, "\"version\"") != 0;
    return id && name && ver;
}

/* pull "key":"value" out of a flat manifest object */
bool np_store_manifest_get(const char *json, const char *key, char *out, size_t n)
{
    if (!json || !key || !out || n == 0) return false;
    char pat[24];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return false;
    p += strlen(pat);
    while (*p == ' ' || *p == ':') p++;
    if (*p != '"') return false;
    p++;
    size_t k = 0;
    while (*p && *p != '"' && k + 1 < n) out[k++] = *p++;
    out[k] = 0;
    return k > 0;
}
