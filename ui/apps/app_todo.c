#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>
#include <string.h>

static np_todo_t g_todo;
static bool      g_seeded;
static lv_obj_t *g_tc;

static void todo_toggle_cb(lv_event_t *e)
{
    np_todo_toggle(&g_todo, (int)(intptr_t)lv_event_get_user_data(e));
    lv_obj_clean(g_tc);
    app_todo(g_tc);
    lv_obj_update_layout(g_tc);
}

static void todo_add_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    char b[24];
    snprintf(b, sizeof(b), np_t("New task %d"), g_todo.n + 1);
    np_todo_add(&g_todo, b);
    lv_obj_clean(g_tc);
    app_todo(g_tc);
    lv_obj_update_layout(g_tc);
}

void app_todo(lv_obj_t *c)
{
    if (!g_seeded) { np_todo_init(&g_todo); g_seeded = true; }
    g_tc = c;

    lv_obj_t *head = np_box(c);
    lv_obj_set_size(head, lv_pct(100), 20);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(head, "Today", NP_F_S, NP_C_T2);
    lv_obj_t *sp = np_box(head); lv_obj_set_flex_grow(sp, 1);
    char left[12];
    snprintf(left, sizeof(left), np_t("%d left"), np_todo_left(&g_todo));
    np_pill(head, left, NP_C_ACC);

    for (int i = 0; i < g_todo.n; i++) {
        lv_obj_t *r = np_card(c);
        lv_obj_set_size(r, lv_pct(100), 52);
        lv_obj_set_style_pad_all(r, 10, 0);
        lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(r, 10, 0);
        lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(r, todo_toggle_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

        /* checkbox */
        lv_obj_t *bx = lv_obj_create(r);
        lv_obj_remove_style_all(bx);
        lv_obj_set_size(bx, 22, 22);
        lv_obj_set_style_radius(bx, 6, 0);
        lv_obj_set_style_bg_color(bx, lv_color_hex(g_todo.it[i].done ? NP_C_ACC : NP_C_PANEL2), 0);
        lv_obj_set_style_bg_opa(bx, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(bx, 1, 0);
        lv_obj_set_style_border_color(bx, lv_color_hex(g_todo.it[i].done ? NP_C_ACC : NP_C_LINE), 0);
        if (g_todo.it[i].done) {
            lv_obj_t *tick = lv_label_create(bx);
            lv_label_set_text(tick, LV_SYMBOL_OK);
            lv_obj_set_style_text_font(tick, NP_F_XS, 0);
            lv_obj_set_style_text_color(tick, lv_color_hex(NP_C_ON_ACC), 0);
            lv_obj_center(tick);
        }

        lv_obj_t *tl = np_label(r, g_todo.it[i].text, NP_F_S,
                                g_todo.it[i].done ? NP_C_T3 : NP_C_T1);
        lv_obj_set_flex_grow(tl, 1);
        lv_obj_set_style_text_decor(tl, g_todo.it[i].done ? LV_TEXT_DECOR_STRIKETHROUGH
                                                          : LV_TEXT_DECOR_NONE, 0);
    }

    lv_obj_t *btn = np_btn(c, "+  Add task", true);
    lv_obj_set_width(btn, lv_pct(100));
    lv_obj_add_event_cb(btn, todo_add_cb, LV_EVENT_CLICKED, NULL);
}
