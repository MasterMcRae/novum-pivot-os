/**
 * Host screen for a .pva script package: renders the node list produced by
 * np_vm into widgets, forwards clicks back into the sandbox, and re-renders when
 * the script asks for it (np.refresh or a timer).
 *
 * The script never receives a widget pointer: it returns a tree, we rebuild it.
 * Rebuilds are deferred through lv_async_call so an event handler can safely
 * delete the button that fired it.
 */
#include "ui.h"
#include "ui_theme.h"
#include "core/np_vm.h"
#include "core/np_pkg.h"
#include <stdio.h>
#include <string.h>

#define NP_CONTENT_W 288   /* 320 - 2 * 16 page padding, the native grid */

typedef struct sc_s {
    np_vm_t  *vm;
    lv_obj_t *root;
    lv_timer_t *tick_timer;
    char     actions[NP_VM_MAX_NODES][24];
    np_node_t nodes[NP_VM_MAX_NODES];
    bool     rebuild_pending;
} sc_t;

/* the one live script host: its VM must be torn down when the screen goes away,
 * otherwise its timers keep repainting whatever screen comes next. */
static struct sc_s *g_cur;

static const lv_font_t *font_of(int px)
{
    switch (px) {
        case 12: return NP_F_XS;
        case 14: return NP_F_S;
        case 16: return NP_F_B;
        case 20: return NP_F_T20;
        case 24: return NP_F_H2;
        case 28: return NP_F_H1;
        default: return NP_F_S;
    }
}

static uint32_t color_of(int idx)
{
    switch (idx) {
        case NP_COL_T2:   return NP_C_T2;
        case NP_COL_T3:   return NP_C_T3;
        case NP_COL_ACC:  return NP_C_ACC;
        case NP_COL_OK:   return NP_C_OK;
        case NP_COL_WARN: return NP_C_WARN;
        case NP_COL_ERR:  return NP_C_ERR;
        case NP_COL_INFO: return NP_C_INFO;
        default:          return NP_C_T1;
    }
}

static void render(sc_t *s);

static void rebuild_async(void *p)
{
    sc_t *s = (sc_t *)p;
    if (s != (sc_t *)g_cur) return;      /* the screen is gone */
    s->rebuild_pending = false;
    render(s);
}

static void schedule(sc_t *s)
{
    if (s->rebuild_pending) return;
    s->rebuild_pending = true;
    lv_async_call(rebuild_async, s);
}

static void on_click(lv_event_t *e)
{
    sc_t *s = (sc_t *)lv_event_get_user_data(e);
    const char *act = (const char *)lv_event_get_param(e);   /* unused */
    (void)act;
    lv_obj_t *w = lv_event_get_current_target(e);
    const char *name = (const char *)lv_obj_get_user_data(w);
    if (!name || !name[0]) return;
    np_vm_action(s->vm, name);
    schedule(s);
}

static void attach_action(lv_obj_t *w, sc_t *s, int slot)
{
    if (!s->actions[slot][0]) return;
    lv_obj_add_flag(w, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_user_data(w, s->actions[slot]);
    lv_obj_add_event_cb(w, on_click, LV_EVENT_CLICKED, s);
}

static void render_error(sc_t *s)
{
    lv_obj_t *card = np_card(s->root);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    np_lbl_fill(card, "Package failed to run", NP_F_B, NP_C_ERR);
    lv_obj_t *m = np_lbl_fill(card, np_vm_error(s->vm), NP_F_XS, NP_C_T2);
    lv_label_set_long_mode(m, LV_LABEL_LONG_WRAP);
}

static void render(sc_t *s)
{
    lv_obj_clean(s->root);
    int n = np_vm_draw(s->vm, s->nodes, NP_VM_MAX_NODES);
    if (n < 0) { render_error(s); return; }

    lv_obj_t *stack[8] = {0};
    lv_obj_t *grid_w = NULL;      /* the grid row we are filling, if any */
    int       grid_cols = 0;
    for (int i = 0; i < n; i++) {
        np_node_t *nd = &s->nodes[i];
        int d = nd->depth;
        if (d < 0) d = 0;
        if (d > 7) d = 7;
        lv_obj_t *parent = d == 0 ? s->root : stack[d - 1];
        if (!parent) parent = s->root;
        lv_obj_t *w = NULL;

        snprintf(s->actions[i], sizeof(s->actions[i]), "%s", nd->action);
        (void)0;

        switch (nd->kind) {
        case NP_N_FRAME:
        case NP_N_CARD: {
            w = nd->kind == NP_N_CARD ? np_card(parent) : np_box(parent);
            lv_obj_set_width(w, lv_pct(100));
            lv_obj_set_height(w, LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(w, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_style_pad_row(w, 8, 0);
            if (nd->kind == NP_N_FRAME) lv_obj_set_style_pad_all(w, 0, 0);
            if (nd->kind == NP_N_CARD && grid_w && parent == grid_w && grid_cols >= 2) {
                /* a card inside a grid becomes a cell tile, not a full-width row */
                int cell = (NP_CONTENT_W - (grid_cols - 1) * 8) / grid_cols;
                lv_obj_set_width(w, cell);
                lv_obj_set_style_pad_all(w, 10, 0);
            }
            break;
        }
        case NP_N_GRID: {
            w = np_box(parent);
            lv_obj_set_width(w, lv_pct(100));
            lv_obj_set_height(w, LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(w, LV_FLEX_FLOW_ROW_WRAP);
            lv_obj_set_style_pad_column(w, 8, 0);
            lv_obj_set_style_pad_row(w, 8, 0);
            grid_w = w;
            grid_cols = nd->cols > 1 ? nd->cols : 2;
            break;
        }
        case NP_N_ROW:
            w = np_row(parent, nd->text, nd->sub[0] ? nd->sub : NULL, nd->action[0] != 0);
            break;
        case NP_N_LABEL:
            w = np_lbl_fill(parent, nd->text, font_of(nd->size), color_of(nd->color));
            lv_label_set_long_mode(w, LV_LABEL_LONG_WRAP);
            break;
        case NP_N_H1: {
            lv_obj_t *h = np_box(parent);
            lv_obj_set_width(h, lv_pct(100));
            lv_obj_set_height(h, LV_SIZE_CONTENT);
            np_label(h, nd->text, NP_F_H1, color_of(nd->color));
            w = h;
            break;
        }
        case NP_N_SECT:
            np_sect(parent, nd->text);
            w = parent;
            break;
        case NP_N_BTN: {
            lv_obj_t *b = np_btn(parent, nd->text, nd->primary != 0);
            if (grid_w && parent == grid_w && grid_cols >= 2) {
                /* a button inside a grid gets one cell, not the full row */
                int cell = (NP_CONTENT_W - (grid_cols - 1) * 8) / grid_cols;
                lv_obj_set_width(b, cell);
                lv_obj_set_height(b, 40);
                lv_obj_set_style_text_font(b, NP_F_XS, 0);
            } else {
                lv_obj_set_width(b, lv_pct(100));
            }
            w = b;
            break;
        }
        case NP_N_PILL:
            w = np_pill(parent, nd->text, color_of(nd->color ? nd->color : NP_COL_ACC));
            break;
        case NP_N_KV: {
            lv_obj_t *r = np_box(parent);
            lv_obj_set_width(r, lv_pct(100));
            lv_obj_set_height(r, LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
            lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                                  LV_FLEX_ALIGN_CENTER);
            np_label(r, nd->text, NP_F_S, NP_C_T2);
            np_label(r, nd->sub, NP_F_S, color_of(nd->color ? nd->color : NP_COL_T1));
            w = r;
            break;
        }
        case NP_N_ARC: {
            int sz = nd->size >= 80 ? nd->size : 140;
            lv_obj_t *box = np_box(parent);
            lv_obj_set_size(box, lv_pct(100), sz + 8);
            lv_obj_t *a = lv_arc_create(box);
            lv_obj_set_size(a, sz, sz);
            lv_obj_center(a);
            lv_arc_set_rotation(a, 135);
            lv_arc_set_bg_angles(a, 0, 270);
            lv_arc_set_range(a, 0, 100);
            lv_arc_set_value(a, nd->value);
            lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_arc_width(a, 10, LV_PART_MAIN);
            lv_obj_set_style_arc_width(a, 10, LV_PART_INDICATOR);
            lv_obj_set_style_arc_color(a, lv_color_hex(NP_C_LINE), LV_PART_MAIN);
            lv_obj_set_style_arc_color(a, lv_color_hex(NP_C_ACC), LV_PART_INDICATOR);
            lv_obj_set_style_bg_opa(a, LV_OPA_TRANSP, LV_PART_KNOB);
            if (nd->text[0]) {
                lv_obj_t *l = np_label(box, nd->text, NP_F_H1, NP_C_T1);
                lv_obj_center(l);
                if (nd->sub[0]) {
                    lv_obj_t *sb = np_label(box, nd->sub, NP_F_XS, NP_C_T3);
                    lv_obj_align(sb, LV_ALIGN_CENTER, 0, 26);
                }
            }
            w = box;
            break;
        }
        case NP_N_SPACE: {
            w = lv_obj_create(parent);
            lv_obj_remove_style_all(w);
            lv_obj_remove_flag(w, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_size(w, lv_pct(100), nd->size > 0 ? nd->size : 8);
            break;
        }
        case NP_N_ICON: {
            int sz = nd->size >= 20 ? nd->size : 46;
            lv_obj_t *box = np_box(parent);
            lv_obj_set_size(box, lv_pct(100), sz);
            lv_obj_t *ic = np_icon(box, np_icon_from_name(nd->icon), sz);
            lv_obj_align(ic, LV_ALIGN_LEFT_MID, 0, 0);
            w = box;
            break;
        }
        default:
            break;
        }

        if (w && w != parent) {
            stack[d] = w;
            if (nd->kind == NP_N_GRID) {
                int cols = nd->cols > 0 ? nd->cols : 2;
                lv_obj_set_style_flex_main_place(w, LV_FLEX_ALIGN_START, 0);
            }
            attach_action(w, s, i);
        } else if (w == parent) {
            stack[d] = parent;
        }
    }
}

static void on_tick(lv_timer_t *t)
{
    sc_t *s = (sc_t *)lv_timer_get_user_data(t);
    np_vm_tick(s->vm, (unsigned)lv_tick_get());
    if (np_vm_dirty(s->vm)) schedule(s);
}

void app_script_close_current(void)
{
    sc_t *s = (sc_t *)g_cur;
    if (!s) return;
    g_cur = NULL;
    if (s->tick_timer) { lv_timer_delete(s->tick_timer); s->tick_timer = NULL; }
    if (s->vm) { np_vm_close(s->vm); s->vm = NULL; }
    lv_free(s);
}

static char s_title[48];      /* nav stack keeps the pointer, so keep it alive */
static char s_app_id[20];

static void script_screen(lv_obj_t *content)
{
    np_pkg_t pk;
    if (!np_pkg_find_installed(s_app_id, &pk)) {
        np_lbl_fill(content, np_t("Package not installed"), NP_F_B, NP_C_ERR);
        return;
    }
    sc_t *s = (sc_t *)lv_malloc(sizeof(sc_t));
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->root = content;
    s->vm = np_vm_open(pk.id, pk.dir);
    if (!s->vm) { lv_free(s); return; }
    g_cur = s;
    render(s);
    s->tick_timer = lv_timer_create(on_tick, 100, s);
}

void app_script_open(const char *id)
{
    np_pkg_t pk;
    size_t k = 0;
    while (id && id[k] && k + 1 < sizeof(s_app_id)) { s_app_id[k] = id[k]; k++; }
    s_app_id[k] = 0;
    if (np_pkg_find_installed(s_app_id, &pk))
        snprintf(s_title, sizeof(s_title), "%s", pk.name[0] ? pk.name : pk.id);
    else
        snprintf(s_title, sizeof(s_title), "%s", s_app_id);
    np_nav_push(s_title, script_screen);
}

