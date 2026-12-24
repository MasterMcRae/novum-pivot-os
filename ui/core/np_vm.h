/**
 * Novum Pivot OS — script runtime (Lua 5.4) exposed as a plain C API.
 *
 * No LVGL here on purpose: the VM evaluates a script's `view()` function into a
 * flat node list, and the UI layer (apps/app_script.c) turns that list into
 * widgets. That keeps the whole sandbox testable from a headless test binary
 * and lets the same code run in the simulator and on the ESP32.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>

#define NP_VM_MAX_NODES 72

enum {
    NP_N_FRAME = 0, NP_N_CARD, NP_N_ROW, NP_N_LABEL, NP_N_H1, NP_N_SECT,
    NP_N_BTN, NP_N_PILL, NP_N_KV, NP_N_ARC, NP_N_SPACE, NP_N_GRID, NP_N_ICON
};

enum { NP_AL_LEFT = 0, NP_AL_CENTER, NP_AL_RIGHT };
enum { NP_COL_T1 = 0, NP_COL_T2, NP_COL_T3, NP_COL_ACC, NP_COL_OK,
       NP_COL_WARN, NP_COL_ERR, NP_COL_INFO };

typedef struct {
    unsigned char kind;
    int  depth;              /* nesting level, 0 = root */
    char text[80];
    char sub[56];
    char action[24];
    char icon[12];           /* icon token, resolved by the UI layer */
    int  size;               /* px: font size, icon size, arc size */
    int  value;              /* arc / bar, 0..100 */
    int  color;              /* NP_COL_* */
    int  align;              /* NP_AL_* */
    int  primary;
    int  cols;               /* grid columns */
} np_node_t;

typedef struct np_vm np_vm_t;

/* Open a package directory that contains manifest.json + main.lua.
 * Returns NULL only when the host is out of memory; script errors are reported
 * through np_vm_error() so the UI can show them instead of crashing. */
np_vm_t *np_vm_open(const char *app_id, const char *dir);
void     np_vm_close(np_vm_t *vm);

bool        np_vm_ok(const np_vm_t *vm);
const char *np_vm_error(const np_vm_t *vm);
const char *np_vm_id(const np_vm_t *vm);

/* Evaluate view() into out[]. Returns the node count, or -1 after an error. */
int  np_vm_draw(np_vm_t *vm, np_node_t *out, int max);

/* Dispatch a click: calls on_action(name) inside the sandbox. */
void np_vm_action(np_vm_t *vm, const char *action);
/* Run due np.every() callbacks; call it about 10x per second. */
void np_vm_tick(np_vm_t *vm, unsigned now_ms);
/* Called by the script (np.refresh) or set by an action; the UI redraws. */
bool np_vm_dirty(const np_vm_t *vm);
void np_vm_ack(np_vm_t *vm);

unsigned np_vm_steps(const np_vm_t *vm);   /* instructions run so far, tests/debug */
size_t   np_vm_mem(const np_vm_t *vm);     /* bytes held by the sandbox heap */
