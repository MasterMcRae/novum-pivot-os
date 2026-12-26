/**
 * App store catalog (V2).
 *
 * One table is the single source of truth for: the store list, the store detail
 * page, launcher page 2 and the .pva package reader. State (installed / not) is
 * plain data so it can be exported to NVS and re-imported at boot.
 */
#include "../core.h"
#include "np_pkg.h"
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

/* ---- third-party packages (.pva): scanned from the SD card, state from disk ---- */
/* A 16 GB card holds far more than the UI can show; 26 is the RAM ceiling we
 * accept for the catalog (26 * ~364 B scan buffer + 26 catalog slots). */
#define DYN_MAX 26

typedef struct {
    np_store_app_t app;
    char id[20], name[48], version[12], desc[96];
} dyn_slot_t;

static dyn_slot_t DYN[DYN_MAX];
static int  DYN_N;
static bool s_ready;
static bool s_synced;

static int cat_from_token(const char *tok)
{
    if (!strcmp(tok, "focus")) return NP_CAT_FOCUS;
    if (!strcmp(tok, "game"))  return NP_CAT_GAME;
    if (!strcmp(tok, "system")) return NP_CAT_SYSTEM;
    return NP_CAT_TOOL;
}

/* Merge the packages found on the storage into the catalog. Called lazily on the
 * first query and again by np_store_rescan() after an install / uninstall. */
static void np_store_sync(void)
{
    if (s_synced) return;
    s_synced = true;
    DYN_N = 0;

    static np_pkg_t pk[DYN_MAX];          /* static: 26 * ~364 B is too much for the stack */
    int ns = np_pkg_scan_src(pk, DYN_MAX);
    for (int i = 0; i < ns && DYN_N < DYN_MAX; i++) {
        bool dup = false;
        for (int k = 0; k < CAT_N; k++) if (!strcmp(CAT[k].id, pk[i].id)) dup = true;
        for (int k = 0; k < DYN_N; k++) if (!strcmp(DYN[k].id, pk[i].id)) dup = true;
        if (dup) continue;

        dyn_slot_t *d = &DYN[DYN_N++];
        snprintf(d->id, sizeof(d->id), "%s", pk[i].id);
        snprintf(d->name, sizeof(d->name), "%s", pk[i].name[0] ? pk[i].name : pk[i].id);
        snprintf(d->version, sizeof(d->version), "%s", pk[i].version[0] ? pk[i].version : "1.0.0");
        snprintf(d->desc, sizeof(d->desc), "%s",
                 pk[i].desc[0] ? pk[i].desc : "Third-party .pva package written in Lua.");
        d->app.id = d->id;
        d->app.name = d->name;
        d->app.version = d->version;
        d->app.desc = d->desc;
        d->app.category = cat_from_token(pk[i].category);
        d->app.size_kb = pk[i].size_kb;
        d->app.icon = np_icon_from_name(pk[i].icon[0] ? pk[i].icon : "ai");
        d->app.flags = NP_PKG_SCRIPT;
        d->app.installed = np_pkg_installed(pk[i].id);
    }

    /* readdir order differs between FAT and ext4; sort by category then name so
     * the store reads the same on the device and in the simulator. */
    for (int i = 1; i < DYN_N; i++) {
        dyn_slot_t tmp = DYN[i];
        int j = i - 1;
        while (j >= 0 && (DYN[j].app.category > tmp.app.category ||
                          (DYN[j].app.category == tmp.app.category &&
                           strcmp(DYN[j].name, tmp.name) > 0))) {
            DYN[j + 1] = DYN[j];
            j--;
        }
        DYN[j + 1] = tmp;
    }
    /* moving a slot moves its buffers, so re-point the catalog at its own copy */
    for (int i = 0; i < DYN_N; i++) {
        DYN[i].app.id = DYN[i].id;
        DYN[i].app.name = DYN[i].name;
        DYN[i].app.version = DYN[i].version;
        DYN[i].app.desc = DYN[i].desc;
    }
}

void np_store_rescan(void)
{
    s_synced = false;
    np_store_sync();
    for (int i = 0; i < DYN_N; i++) DYN[i].app.installed = np_pkg_installed(DYN[i].id);
}

static void ensure(void)
{
    if (s_ready) return;
    for (int i = 0; i < CAT_N; i++)
        CAT[i].installed = (CAT[i].flags & NP_PKG_BUILTIN) != 0;
    s_ready = true;
}

static int total(void) { ensure(); np_store_sync(); return CAT_N + DYN_N; }

void np_store_reset(void)
{
    for (int i = 0; i < CAT_N; i++) {
        CAT[i].installed = (CAT[i].flags & NP_PKG_BUILTIN) != 0;
        CAT[i].flags &= (uint8_t)~NP_PKG_UPDATE;
    }
    s_ready = true;
}

int np_store_count(void) { return total(); }

const np_store_app_t *np_store_at(int i)
{
    ensure();
    np_store_sync();
    if (i < 0) return 0;
    if (i < CAT_N) return &CAT[i];
    i -= CAT_N;
    if (i >= DYN_N) return 0;
    return &DYN[i].app;
}

const np_store_app_t *np_store_find(const char *id)
{
    ensure();
    if (!id) return 0;
    for (int i = 0; i < CAT_N; i++)
        if (!strcmp(CAT[i].id, id)) return &CAT[i];
    for (int i = 0; i < DYN_N; i++)
        if (!strcmp(DYN[i].id, id)) return &DYN[i].app;
    return 0;
}

int np_store_index(const char *id)
{
    ensure();
    np_store_sync();
    if (!id) return -1;
    for (int i = 0; i < CAT_N; i++)
        if (!strcmp(CAT[i].id, id)) return i;
    for (int i = 0; i < DYN_N; i++)
        if (!strcmp(DYN[i].id, id)) return CAT_N + i;
    return -1;
}

bool np_store_install(const char *id)
{
    ensure();
    const np_store_app_t *f = np_store_find(id);
    if (!f) return false;
    if (f->flags & NP_PKG_SCRIPT) {           /* copy the package folder */
        np_pkg_t pk;
        if (np_pkg_find_installed(id, NULL)) { np_store_rescan(); return true; }
        static np_pkg_t list[DYN_MAX];
        int n = np_pkg_scan_src(list, DYN_MAX);
        for (int i = 0; i < n; i++)
            if (!strcmp(list[i].id, id)) {
                if (!np_pkg_install(&list[i])) return false;
                np_store_rescan();
                return np_pkg_installed(id);
            }
        (void)pk;
        return false;
    }
    np_store_app_t *a = (np_store_app_t *)f;
    a->installed = true;
    a->flags &= (uint8_t)~NP_PKG_UPDATE;
    return true;
}

bool np_store_uninstall(const char *id)
{
    ensure();
    const np_store_app_t *f = np_store_find(id);
    if (!f || (f->flags & NP_PKG_BUILTIN)) return false;   /* system apps stay */
    if (f->flags & NP_PKG_SCRIPT) {
        if (!np_pkg_remove(id)) return false;
        np_store_rescan();
        return true;
    }
    ((np_store_app_t *)f)->installed = false;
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
    int n = 0, tot = total();
    for (int i = 0; i < tot; i++) {
        const np_store_app_t *a = np_store_at(i);
        if (!(a->flags & NP_PKG_BUILTIN) && a->installed) n++;
    }
    return n;
}

int np_store_total_installed(void)
{
    int n = 0, tot = total();
    for (int i = 0; i < tot; i++) if (np_store_at(i)->installed) n++;
    return n;
}

int np_store_user_count(void)
{
    int n = 0, tot = total();
    for (int i = 0; i < tot; i++)
        if (!(np_store_at(i)->flags & NP_PKG_BUILTIN)) n++;
    return n;
}

/* installed packages, in catalog order — the launcher shelf walks this */
int np_store_collect_installed(const np_store_app_t **out, int max)
{
    int n = 0, tot = total();
    for (int i = 0; i < tot && n < max; i++) {
        const np_store_app_t *a = np_store_at(i);
        if (!(a->flags & NP_PKG_BUILTIN) && a->installed) out[n++] = a;
    }
    return n;
}

int np_store_category_count(int category)
{
    int n = 0, tot = total();
    for (int i = 0; i < tot; i++)
        if (category == NP_CAT_ALL || np_store_at(i)->category == category) n++;
    return n;
}

const np_store_app_t *np_store_category_at(int category, int i)
{
    int n = 0, tot = total();
    for (int k = 0; k < tot; k++) {
        const np_store_app_t *a = np_store_at(k);
        if (category != NP_CAT_ALL && a->category != category) continue;
        if (n == i) return a;
        n++;
    }
    return 0;
}

int np_store_disk_kb(void)
{
    int kb = 0, tot = total();
    for (int i = 0; i < tot; i++) {
        const np_store_app_t *a = np_store_at(i);
        if (a->installed) kb += a->size_kb;
    }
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
