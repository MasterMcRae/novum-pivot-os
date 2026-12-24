/**
 * .pva package handling: scan, install, remove.
 *
 * A package is a directory with manifest.json and a payload (usually main.lua):
 *   user side   <src>/<any-name>/     -> what the store offers to install
 *   installed   <apps>/<id>/          -> what the launcher can open
 * Install = copy the directory under its id; remove = delete it. Both paths are
 * plain POSIX, so the same code runs on the simulator and on the ESP32 (VFS).
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char id[20];
    char name[48];
    char version[12];
    char desc[96];
    char entry[40];
    char icon[12];
    char category[10];
    char dir[120];
    int  size_kb;
    bool has_store_perm;
    bool has_net_perm;
} np_pkg_t;

const char *np_pkg_src_dir(void);    /* where uninstalled packages live */
const char *np_pkg_apps_dir(void);   /* where installed packages live */

/* Scan a directory for package folders. Returns how many were filled. */
int np_pkg_scan(const char *root, np_pkg_t *out, int max);
int np_pkg_scan_src(np_pkg_t *out, int max);
int np_pkg_scan_installed(np_pkg_t *out, int max);

/* Find an installed package by id (dir filled in), false when absent. */
bool np_pkg_find_installed(const char *id, np_pkg_t *out);
bool np_pkg_installed(const char *id);

/* Install from src dir into apps dir; false when the copy fails. */
bool np_pkg_install(const np_pkg_t *p);
/* Remove an installed package (no-op when it is not installed). */
bool np_pkg_remove(const char *id);

bool np_pkg_manifest_ok(const char *json);
bool np_pkg_manifest_get(const char *json, const char *key, char *out, size_t n);
int  np_pkg_dir_kb(const char *dir);
