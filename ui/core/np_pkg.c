#include "np_pkg.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <dirent.h>

#if defined(ESP_PLATFORM)
#define PKG_SRC_DIR  "/sdcard/pva"
#define PKG_APPS_DIR "/data/apps"
#else
#define PKG_SRC_DIR  "samples/pva"
#define PKG_APPS_DIR "sim/fs/apps"
#endif

const char *np_pkg_src_dir(void)  { return PKG_SRC_DIR; }
const char *np_pkg_apps_dir(void) { return PKG_APPS_DIR; }

static void copy_str(char *dst, size_t n, const char *src)
{
    if (!src) { dst[0] = 0; return; }
    snprintf(dst, n, "%s", src);
}

bool np_pkg_manifest_ok(const char *json)
{
    if (!json) return false;
    return strstr(json, "\"id\"") && strstr(json, "\"name\"") && strstr(json, "\"version\"");
}

bool np_pkg_manifest_get(const char *json, const char *key, char *out, size_t n)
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

static bool is_dir(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

int np_pkg_dir_kb(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d) return 0;
    long bytes = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char p[200];
        snprintf(p, sizeof(p), "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(p, &st) == 0 && S_ISREG(st.st_mode)) bytes += (long)st.st_size;
    }
    closedir(d);
    int kb = (int)((bytes + 1023) / 1024);
    return kb < 1 ? 1 : kb;
}

static bool read_manifest(const char *dir, char *buf, size_t n)
{
    char path[200];
    snprintf(path, sizeof(path), "%s/manifest.json", dir);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    size_t got = fread(buf, 1, n - 1, f);
    fclose(f);
    buf[got] = 0;
    return true;
}

/* A package must have a manifest with id/name/version and a payload file. */
static bool load_one(const char *dir, np_pkg_t *p)
{
    char json[512];
    if (!read_manifest(dir, json, sizeof(json))) return false;
    if (!np_pkg_manifest_ok(json)) return false;

    memset(p, 0, sizeof(*p));
    copy_str(p->dir, sizeof(p->dir), dir);
    if (!np_pkg_manifest_get(json, "id", p->id, sizeof(p->id))) return false;
    np_pkg_manifest_get(json, "name", p->name, sizeof(p->name));
    np_pkg_manifest_get(json, "version", p->version, sizeof(p->version));
    np_pkg_manifest_get(json, "desc", p->desc, sizeof(p->desc));
    np_pkg_manifest_get(json, "entry", p->entry, sizeof(p->entry));
    np_pkg_manifest_get(json, "icon", p->icon, sizeof(p->icon));
    np_pkg_manifest_get(json, "category", p->category, sizeof(p->category));
    p->has_store_perm = strstr(json, "\"store\"") != NULL;
    p->has_net_perm = strstr(json, "\"net\"") != NULL;
    p->size_kb = np_pkg_dir_kb(dir);

    /* payload: entry "script:main.lua" -> main.lua must exist */
    const char *script = "/main.lua";
    if (!strncmp(p->entry, "script:", 7) && p->entry[7]) script = p->entry + 7;
    char path[220];
    snprintf(path, sizeof(path), "%s/%s", dir, script[0] == '/' ? script + 1 : script);
    struct stat st;
    if (stat(path, &st) != 0) return false;
    return true;
}

int np_pkg_scan(const char *root, np_pkg_t *out, int max)
{
    if (!root || !out || max <= 0) return 0;
    DIR *d = opendir(root);
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    while (n < max && (e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char path[200];
        snprintf(path, sizeof(path), "%s/%s", root, e->d_name);
        if (!is_dir(path)) continue;
        if (load_one(path, &out[n])) n++;
    }
    closedir(d);
    return n;
}

int np_pkg_scan_src(np_pkg_t *out, int max)       { return np_pkg_scan(PKG_SRC_DIR, out, max); }
int np_pkg_scan_installed(np_pkg_t *out, int max) { return np_pkg_scan(PKG_APPS_DIR, out, max); }

bool np_pkg_find_installed(const char *id, np_pkg_t *out)
{
    if (!id) return false;
    char dir[160];
    snprintf(dir, sizeof(dir), "%s/%s", PKG_APPS_DIR, id);
    if (!is_dir(dir)) return false;
    if (out) return load_one(dir, out);
    char json[512];
    return read_manifest(dir, json, sizeof(json)) && np_pkg_manifest_ok(json);
}

bool np_pkg_installed(const char *id) { return np_pkg_find_installed(id, NULL); }

static bool copy_file(const char *from, const char *to)
{
    FILE *a = fopen(from, "rb");
    if (!a) return false;
    FILE *b = fopen(to, "wb");
    if (!b) { fclose(a); return false; }
    char buf[512];
    size_t got;
    bool ok = true;
    while ((got = fread(buf, 1, sizeof(buf), a)) > 0)
        if (fwrite(buf, 1, got, b) != got) { ok = false; break; }
    fclose(a);
    fclose(b);
    return ok;
}

static void mkdir_p(const char *path)
{
#if defined(_WIN32)
    _mkdir(path);
#else
    mkdir(path, 0775);
#endif
}

bool np_pkg_install(const np_pkg_t *p)
{
    if (!p || !p->id[0]) return false;
    mkdir_p(PKG_APPS_DIR);
    char dst[200];
    snprintf(dst, sizeof(dst), "%s/%s", PKG_APPS_DIR, p->id);
    mkdir_p(dst);

    DIR *d = opendir(p->dir);
    if (!d) return false;
    struct dirent *e;
    bool ok = true;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        char from[260], to[260];
        snprintf(from, sizeof(from), "%s/%s", p->dir, e->d_name);
        snprintf(to, sizeof(to), "%s/%s", dst, e->d_name);
        struct stat st;
        if (stat(from, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        if (!copy_file(from, to)) ok = false;
    }
    closedir(d);
    return ok;
}

static void rm_rf(const char *path)
{
    DIR *d = opendir(path);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d))) {
            if (e->d_name[0] == '.') continue;
            char p[260];
            snprintf(p, sizeof(p), "%s/%s", path, e->d_name);
            struct stat st;
            if (stat(p, &st) == 0 && S_ISDIR(st.st_mode)) rm_rf(p);
            else remove(p);
        }
        closedir(d);
    }
    remove(path);
}

bool np_pkg_remove(const char *id)
{
    if (!id || !id[0]) return false;
    char dir[200];
    snprintf(dir, sizeof(dir), "%s/%s", PKG_APPS_DIR, id);
    if (!is_dir(dir)) return false;
    rm_rf(dir);
    return !is_dir(dir);
}
