/**
 * Sandboxed Lua 5.4 runtime for third-party .pva apps.
 *
 * Design notes (why it is shaped like this):
 *  - One lua_State per app, closed when you leave the app: no cross-app state,
 *    no shared globals, no long-lived heap.
 *  - Custom allocator with a hard cap. A package that allocates past the cap
 *    gets a normal Lua error, which we surface as a card instead of a reset.
 *  - Instruction-count hook: every script entry point (load, view, on_action,
 *    timer) runs under a step budget, so `while true do end` cannot hang the UI.
 *  - No `io`, `os`, `package`, `debug`, `load`, `dofile`, `require`. A script can
 *    only touch what `np.*` exposes, and `np.store` needs the "store" permission
 *    declared in manifest.json.
 *  - The UI is a declarative tree: `view()` returns tables and the C renderer
 *    maps them to widgets. No widget pointers ever reach Lua, so a script cannot
 *    corrupt the object graph or keep stale handles after a rebuild.
 */
#include "np_vm.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

#define NP_VM_MEM_CAP    (192u * 1024u)   /* per app, PSRAM friendly */
#define NP_VM_STEP_CAP   400000u          /* instructions per entry point */
#define NP_VM_TIMERS     6
#define NP_VM_KV         12

typedef struct {
    int      ref;
    unsigned interval;
    unsigned due;
} np_timer_t;

struct np_vm {
    lua_State *L;
    char       id[20];
    char       dir[96];
    char       err[96];
    bool       ok;
    bool       store_perm;
    bool       dirty;

    size_t     mem_used;
    size_t     mem_cap;
    size_t     mem_peak;

    unsigned   steps;
    unsigned   step_cap;
    bool       aborted;

    np_timer_t timer[NP_VM_TIMERS];
    int        ntimers;

    /* per-app key/value store, backed by the package dir (kv.txt in sim) */
    char       kv_key[NP_VM_KV][20];
    char       kv_val[NP_VM_KV][48];
    int        kv_n;
};

/* ---------------- memory quota ---------------- */
static void *vm_alloc(void *ud, void *ptr, size_t osz, size_t nsz)
{
    np_vm_t *vm = (np_vm_t *)ud;
    if (nsz == 0) {
        if (ptr) {
            vm->mem_used -= osz;
            free(ptr);
        }
        return NULL;
    }
    if (vm->mem_used - (ptr ? osz : 0) + nsz > vm->mem_cap) return NULL;   /* quota */
    void *n = realloc(ptr, nsz);
    if (!n) return NULL;
    vm->mem_used = vm->mem_used - (ptr ? osz : 0) + nsz;
    if (vm->mem_used > vm->mem_peak) vm->mem_peak = vm->mem_used;
    return n;
}

/* vm pointer lives in the registry: Lua 5.4 has no lua_setextraspace */
static np_vm_t *vm_of(lua_State *L)
{
    lua_getfield(L, LUA_REGISTRYINDEX, "np_vm");
    np_vm_t *vm = (np_vm_t *)lua_touserdata(L, -1);
    lua_pop(L, 1);
    return vm;
}

/* ---------------- instruction budget ---------------- */
static void vm_hook(lua_State *L, lua_Debug *ar)
{
    np_vm_t *vm = vm_of(L);
    (void)ar;
    vm->steps += 1000;
    if (vm->steps > vm->step_cap) {
        vm->aborted = true;
        luaL_error(L, "script ran too long");
    }
}

static void vm_arm(lua_State *L, np_vm_t *vm)
{
    vm->steps = 0;
    vm->aborted = false;
    lua_sethook(L, vm_hook, LUA_MASKCOUNT, 1000);
}

static void vm_disarm(lua_State *L) { lua_sethook(L, NULL, 0, 0); }

static void vm_fail(np_vm_t *vm, const char *what)
{
    const char *msg = lua_tostring(vm->L, -1);
    snprintf(vm->err, sizeof(vm->err), "%s: %s", what, msg ? msg : "?");
    vm->ok = false;
    lua_pop(vm->L, 1);
    vm_disarm(vm->L);
}

/* ---------------- utf8 safe copy ---------------- */
static void utf8_copy(char *dst, size_t n, const char *src)
{
    if (n == 0) return;
    if (!src) { dst[0] = 0; return; }
    size_t len = strlen(src);
    if (len < n) { memcpy(dst, src, len + 1); return; }
    size_t cut = n - 1;
    while (cut > 0 && ((unsigned char)src[cut] & 0xC0) == 0x80) cut--;
    memcpy(dst, src, cut);
    dst[cut] = 0;
}

/* ---------------- permissions ---------------- */
static bool has_perm(np_vm_t *vm, const char *want)
{
    char path[128];
    snprintf(path, sizeof(path), "%s/manifest.json", vm->dir);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    char buf[512];
    size_t got = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[got] = 0;
    const char *p = strstr(buf, "\"perm\"");
    if (!p) return false;
    const char *end = strchr(p, ']');
    if (!end) return false;
    size_t span = (size_t)(end - p);
    char slice[160];
    if (span >= sizeof(slice)) span = sizeof(slice) - 1;
    memcpy(slice, p, span);
    slice[span] = 0;
    return strstr(slice, want) != 0;
}

/* ---------------- KV store ---------------- */
static void kv_load(np_vm_t *vm)
{
    vm->kv_n = 0;
    char path[128];
    snprintf(path, sizeof(path), "%s/kv.txt", vm->dir);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char line[96];
    while (vm->kv_n < NP_VM_KV && fgets(line, sizeof(line), f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq++ = 0;
        char *nl = strchr(eq, '\n');
        if (nl) *nl = 0;
        utf8_copy(vm->kv_key[vm->kv_n], sizeof(vm->kv_key[0]), line);
        utf8_copy(vm->kv_val[vm->kv_n], sizeof(vm->kv_val[0]), eq);
        vm->kv_n++;
    }
    fclose(f);
}

static void kv_save(np_vm_t *vm)
{
    char path[128];
    snprintf(path, sizeof(path), "%s/kv.txt", vm->dir);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    for (int i = 0; i < vm->kv_n; i++) fprintf(f, "%s=%s\n", vm->kv_key[i], vm->kv_val[i]);
    fclose(f);
}

static int kv_find(np_vm_t *vm, const char *k)
{
    for (int i = 0; i < vm->kv_n; i++)
        if (!strcmp(vm->kv_key[i], k)) return i;
    return -1;
}

/* ---------------- np.* API ---------------- */
#define VM_OF(L) vm_of(L)

static int l_log(lua_State *L)
{
    int n = lua_gettop(L);
    char line[128];
    size_t off = 0;
    for (int i = 1; i <= n && off + 2 < sizeof(line); i++) {
        const char *s = luaL_tolstring(L, i, NULL);
        off += (size_t)snprintf(line + off, sizeof(line) - off, "%s%s", i > 1 ? " " : "", s);
        lua_pop(L, 1);
    }
    fprintf(stderr, "[pva] %s\n", line);
    return 0;
}

static int l_store_get(lua_State *L)
{
    np_vm_t *vm = VM_OF(L);
    const char *k = luaL_checkstring(L, 1);
    if (!vm->store_perm) { lua_pushnil(L); return 1; }
    int i = kv_find(vm, k);
    if (i < 0) lua_pushnil(L);
    else lua_pushstring(L, vm->kv_val[i]);
    return 1;
}

static int l_store_set(lua_State *L)
{
    np_vm_t *vm = VM_OF(L);
    const char *k = luaL_checkstring(L, 1);
    if (!vm->store_perm) return 0;
    char val[48] = "";
    if (!lua_isnil(L, 2)) utf8_copy(val, sizeof(val), luaL_tolstring(L, 2, NULL));
    int i = kv_find(vm, k);
    if (i < 0) {
        if (vm->kv_n >= NP_VM_KV) return 0;
        i = vm->kv_n++;
        utf8_copy(vm->kv_key[i], sizeof(vm->kv_key[0]), k);
    }
    utf8_copy(vm->kv_val[i], sizeof(vm->kv_val[0]), val);
    kv_save(vm);
    return 0;
}

static int l_every(lua_State *L)
{
    np_vm_t *vm = VM_OF(L);
    unsigned ms = (unsigned)luaL_checkinteger(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    if (ms < 100) ms = 100;
    if (vm->ntimers >= NP_VM_TIMERS) return 0;
    lua_pushvalue(L, 2);
    int ref = luaL_ref(L, LUA_REGISTRYINDEX);
    vm->timer[vm->ntimers].ref = ref;
    vm->timer[vm->ntimers].interval = ms;
    vm->timer[vm->ntimers].due = ms;
    vm->ntimers++;
    return 0;
}

static int l_now(lua_State *L) { lua_pushinteger(L, (lua_Integer)time(NULL)); return 1; }

static int l_refresh(lua_State *L)
{
    VM_OF(L)->dirty = true;
    return 0;
}

/* np.ui.<kind>(table) -> node table with __k set */
static void node_set_kind(lua_State *L, const char *kind, int nargs)
{
    if (nargs == 0 || !lua_istable(L, 1)) {
        lua_createtable(L, 0, 1);
    } else {
        lua_pushvalue(L, 1);
    }
    lua_pushstring(L, kind);
    lua_setfield(L, -2, "__k");
}

static int ui_make(lua_State *L)
{
    const char *kind = lua_tostring(L, lua_upvalueindex(1));
    node_set_kind(L, kind, lua_gettop(L));
    return 1;
}

static const char *UI_KINDS[] = {
    "frame", "card", "row", "label", "h1", "sect", "btn", "pill",
    "kv", "arc", "space", "grid", "icon",
};

static int kind_of(const char *k)
{
    static const char *names[] = {"frame","card","row","label","h1","sect",
                                  "btn","pill","kv","arc","space","grid","icon"};
    for (int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++)
        if (k && !strcmp(k, names[i])) return i;
    return -1;
}

static const struct { const char *tok; int idx; } COL_TOK[] = {
    {"t1", NP_COL_T1}, {"t2", NP_COL_T2}, {"t3", NP_COL_T3},
    {"acc", NP_COL_ACC}, {"ok", NP_COL_OK}, {"warn", NP_COL_WARN},
    {"err", NP_COL_ERR}, {"info", NP_COL_INFO},
};

static int col_of(const char *tok)
{
    for (int i = 0; i < (int)(sizeof(COL_TOK) / sizeof(COL_TOK[0])); i++)
        if (tok && !strcmp(tok, COL_TOK[i].tok)) return COL_TOK[i].idx;
    return NP_COL_T1;
}

static void node_from_table(lua_State *L, int idx, np_node_t *n, int depth)
{
    memset(n, 0, sizeof(*n));
    n->depth = depth;
    n->size = 14;
    n->align = NP_AL_LEFT;
    n->cols = 2;
    lua_pushvalue(L, idx);
    lua_getfield(L, -1, "__k");
    const char *k = lua_tostring(L, -1);
    lua_pop(L, 1);
    int kind = kind_of(k);
    n->kind = (unsigned char)(kind < 0 ? NP_N_LABEL : kind);

    lua_getfield(L, -1, "text");
    if (lua_isstring(L, -1)) utf8_copy(n->text, sizeof(n->text), lua_tostring(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, -1, "sub");
    if (lua_isstring(L, -1)) utf8_copy(n->sub, sizeof(n->sub), lua_tostring(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, -1, "label");
    if (lua_isstring(L, -1) && !n->text[0]) utf8_copy(n->text, sizeof(n->text), lua_tostring(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, -1, "value");
    /* a real string wins over lua_isnumber(): Lua counts "0" / "12" as numbers
     * too, and kv{value="0"} must still print the "0" on the right. */
    if (lua_type(L, -1) == LUA_TSTRING) {
        if (!n->sub[0]) utf8_copy(n->sub, sizeof(n->sub), lua_tostring(L, -1));
    } else if (lua_isnumber(L, -1)) {
        n->value = (int)lua_tointeger(L, -1);
    }
    lua_pop(L, 1);

    lua_getfield(L, -1, "action");
    if (lua_isstring(L, -1)) utf8_copy(n->action, sizeof(n->action), lua_tostring(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, -1, "icon");
    if (lua_isstring(L, -1)) utf8_copy(n->icon, sizeof(n->icon), lua_tostring(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, -1, "size");
    if (lua_isnumber(L, -1)) n->size = (int)lua_tointeger(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, -1, "color");
    if (lua_isstring(L, -1)) n->color = col_of(lua_tostring(L, -1));
    lua_pop(L, 1);

    lua_getfield(L, -1, "align");
    if (lua_isstring(L, -1)) {
        const char *a = lua_tostring(L, -1);
        n->align = !strcmp(a, "center") ? NP_AL_CENTER : !strcmp(a, "right") ? NP_AL_RIGHT : NP_AL_LEFT;
    }
    lua_pop(L, 1);

    lua_getfield(L, -1, "primary");
    if (lua_isboolean(L, -1)) n->primary = lua_toboolean(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, -1, "cols");
    if (lua_isnumber(L, -1)) n->cols = (int)lua_tointeger(L, -1);
    lua_pop(L, 1);

    lua_pop(L, 1);   /* the table copy */
}

static int walk(np_vm_t *vm, int idx, int depth, np_node_t *out, int max, int *count)
{
    lua_State *L = vm->L;
    if (*count >= max) return 0;
    int slot = (*count)++;
    node_from_table(L, idx, &out[slot], depth);

    lua_pushvalue(L, idx);
    lua_getfield(L, -1, "children");
    if (lua_istable(L, -1)) {
        int n = (int)lua_rawlen(L, -1);
        for (int i = 1; i <= n; i++) {
            lua_rawgeti(L, -1, i);
            if (lua_istable(L, -1)) walk(vm, lua_gettop(L), depth + 1, out, max, count);
            lua_pop(L, 1);
            if (*count >= max) break;
        }
    }
    lua_pop(L, 2);
    return slot;
}

static int l_icon(lua_State *L)
{
    node_set_kind(L, "icon", lua_gettop(L) ? 1 : 0);
    return 1;
}

static void register_api(np_vm_t *vm)
{
    lua_State *L = vm->L;
    lua_pushglobaltable(L);

    lua_newtable(L);
    lua_pushcfunction(L, l_log);            lua_setfield(L, -2, "log");
    lua_pushcfunction(L, l_now);            lua_setfield(L, -2, "now");
    lua_pushcfunction(L, l_every);          lua_setfield(L, -2, "every");
    lua_pushcfunction(L, l_refresh);        lua_setfield(L, -2, "refresh");

    lua_newtable(L);
    lua_pushcfunction(L, l_store_get);      lua_setfield(L, -2, "get");
    lua_pushcfunction(L, l_store_set);      lua_setfield(L, -2, "set");
    lua_setfield(L, -2, "store");

    lua_newtable(L);   /* np.ui */
    for (int i = 0; i < (int)(sizeof(UI_KINDS) / sizeof(UI_KINDS[0])); i++) {
        lua_pushstring(L, UI_KINDS[i]);            /* upvalue */
        lua_pushcclosure(L, ui_make, 1);
        lua_setfield(L, -2, UI_KINDS[i]);
    }
    lua_setfield(L, -2, "ui");

    lua_setfield(L, -2, "np");
    lua_pop(L, 1);
}

static void sandbox(lua_State *L)
{
    luaL_requiref(L, LUA_GNAME, luaopen_base, 1);           lua_pop(L, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);     lua_pop(L, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);    lua_pop(L, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);     lua_pop(L, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);     lua_pop(L, 1);
    luaL_requiref(L, LUA_COLIBNAME, luaopen_coroutine, 1);  lua_pop(L, 1);

    lua_pushglobaltable(L);
    static const char *kill[] = {"dofile", "loadfile", "load", "require",
                                 "collectgarbage", "rawset", "rawget", "print",
                                 "os", "io", "package", "debug"};
    for (int i = 0; i < (int)(sizeof(kill) / sizeof(kill[0])); i++) {
        lua_pushnil(L);
        lua_setfield(L, -2, kill[i]);
    }
    lua_pop(L, 1);
}

/* ---------------- public API ---------------- */
np_vm_t *np_vm_open(const char *app_id, const char *dir)
{
    np_vm_t *vm = (np_vm_t *)calloc(1, sizeof(*vm));
    if (!vm) return NULL;
    snprintf(vm->id, sizeof(vm->id), "%s", app_id ? app_id : "app");
    snprintf(vm->dir, sizeof(vm->dir), "%s", dir ? dir : ".");
    vm->mem_cap = NP_VM_MEM_CAP;
    vm->step_cap = NP_VM_STEP_CAP;
    vm->ok = true;
    vm->store_perm = has_perm(vm, "store");
    kv_load(vm);

    vm->L = lua_newstate(vm_alloc, vm);
    if (!vm->L) { free(vm); return NULL; }
    lua_pushlightuserdata(vm->L, vm);
    lua_setfield(vm->L, LUA_REGISTRYINDEX, "np_vm");
    sandbox(vm->L);
    register_api(vm);

    char path[160];
    snprintf(path, sizeof(path), "%s/main.lua", vm->dir);
    vm_arm(vm->L, vm);
    if (luaL_loadfile(vm->L, path) != LUA_OK) { vm_fail(vm, "load"); return vm; }
    if (lua_pcall(vm->L, 0, 0, 0) != LUA_OK) { vm_fail(vm, "init"); return vm; }
    vm_disarm(vm->L);
    return vm;
}

void np_vm_close(np_vm_t *vm)
{
    if (!vm) return;
    if (vm->L) lua_close(vm->L);
    free(vm);
}

bool        np_vm_ok(const np_vm_t *vm) { return vm && vm->ok; }
const char *np_vm_error(const np_vm_t *vm) { return vm ? vm->err : "no vm"; }
const char *np_vm_id(const np_vm_t *vm) { return vm ? vm->id : ""; }
bool        np_vm_dirty(const np_vm_t *vm) { return vm && vm->dirty; }
void        np_vm_ack(np_vm_t *vm) { if (vm) vm->dirty = false; }
unsigned    np_vm_steps(const np_vm_t *vm) { return vm ? vm->steps : 0; }
size_t      np_vm_mem(const np_vm_t *vm) { return vm ? vm->mem_used : 0; }

int np_vm_draw(np_vm_t *vm, np_node_t *out, int max)
{
    if (!vm || !vm->ok || !out || max <= 0) return -1;
    lua_State *L = vm->L;
    lua_getglobal(L, "view");
    if (!lua_isfunction(L, -1)) {
        snprintf(vm->err, sizeof(vm->err), "view(): not defined");
        vm->ok = false;
        return -1;
    }
    vm_arm(L, vm);
    if (lua_pcall(L, 0, 1, 0) != LUA_OK) { vm_fail(vm, "view"); return -1; }
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        vm_disarm(L);
        snprintf(vm->err, sizeof(vm->err), "view(): must return a table");
        vm->ok = false;
        return -1;
    }
    int count = 0;
    walk(vm, lua_gettop(L), 0, out, max, &count);
    lua_pop(L, 1);
    vm_disarm(L);
    vm->dirty = false;
    return count;
}

void np_vm_action(np_vm_t *vm, const char *action)
{
    if (!vm || !vm->ok || !action) return;
    lua_State *L = vm->L;
    lua_getglobal(L, "on_action");
    if (!lua_isfunction(L, -1)) { lua_pop(L, 1); return; }
    lua_pushstring(L, action);
    vm_arm(L, vm);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) { vm_fail(vm, "on_action"); return; }
    vm_disarm(L);
    vm->dirty = true;
}

void np_vm_tick(np_vm_t *vm, unsigned now_ms)
{
    if (!vm || !vm->ok) return;
    lua_State *L = vm->L;
    for (int i = 0; i < vm->ntimers; i++) {
        if (now_ms < vm->timer[i].due) continue;
        vm->timer[i].due = now_ms + vm->timer[i].interval;
        lua_rawgeti(L, LUA_REGISTRYINDEX, vm->timer[i].ref);
        if (!lua_isfunction(L, -1)) { lua_pop(L, 1); continue; }
        vm_arm(L, vm);
        if (lua_pcall(L, 0, 0, 0) != LUA_OK) { vm_fail(vm, "timer"); return; }
        vm_disarm(L);
        vm->dirty = true;
    }
}
