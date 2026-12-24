/** Snake: 16x18 grid drawn as one canvas-free grid of rounded cells, D-pad + keys. */
#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>

#define CELL 13

static np_snake_t g_s;
static bool       g_inited;
static lv_timer_t *g_step;

static lv_obj_t *sn_grid;      /* cell container */
static lv_obj_t *sn_score;
static lv_obj_t *sn_over;      /* game-over card, hidden while playing */

static void sn_cell_color(lv_obj_t *o, uint32_t col, lv_opa_t op)
{
    lv_obj_set_style_bg_color(o, lv_color_hex(col), 0);
    lv_obj_set_style_bg_opa(o, op, 0);
}

static lv_obj_t *sn_cell(int x, int y)
{
    lv_obj_t *o = lv_obj_get_child(sn_grid, y * NP_SNAKE_W + x);
    return o;
}

static void sn_paint(void)
{
    if (!sn_grid || !lv_obj_is_valid(sn_grid)) return;
    for (int y = 0; y < NP_SNAKE_H; y++) {
        for (int x = 0; x < NP_SNAKE_W; x++) {
            lv_obj_t *o = sn_cell(x, y);
            if (!o) continue;
            if (np_snake_occupied(&g_s, x, y))
                sn_cell_color(o, NP_C_ACC2, LV_OPA_COVER);
            else if (x == g_s.food.x && y == g_s.food.y)
                sn_cell_color(o, NP_C_WARN, LV_OPA_COVER);
            else
                sn_cell_color(o, NP_C_PANEL2, LV_OPA_40);
        }
    }
    if (sn_score && lv_obj_is_valid(sn_score))
        lv_label_set_text_fmt(sn_score, "SCORE  %03d", g_s.score);
    if (sn_over && lv_obj_is_valid(sn_over)) {
        if (g_s.alive) lv_obj_add_flag(sn_over, LV_OBJ_FLAG_HIDDEN);
        else           lv_obj_clear_flag(sn_over, LV_OBJ_FLAG_HIDDEN);
    }
}

static void sn_step_cb(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (!g_s.alive) return;
    np_snake_step(&g_s);
    sn_paint();
    lv_timer_set_period(g_step, np_snake_speed_ms(&g_s));
}

static void sn_restart(void)
{
    np_snake_init(&g_s);
    if (g_step) lv_timer_set_period(g_step, np_snake_speed_ms(&g_s));
    sn_paint();
}

static void sn_restart_cb(lv_event_t *e) { LV_UNUSED(e); sn_restart(); }

static void sn_dir_cb(lv_event_t *e)
{
    np_snake_set_dir(&g_s, (int)(intptr_t)lv_event_get_user_data(e));
}

static lv_obj_t *sn_key(lv_obj_t *parent, const char *glyph, int dir)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_size(b, 46, 30);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_border_color(b, lv_color_hex(NP_C_LINE), 0);
    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, glyph);
    lv_obj_set_style_text_font(l, NP_F_B, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(NP_C_T1), 0);
    lv_obj_center(l);
    if (dir >= 0) lv_obj_add_event_cb(b, sn_dir_cb, LV_EVENT_CLICKED, (void *)(intptr_t)dir);
    return b;
}

void app_snake(lv_obj_t *c)
{
    if (!g_inited) { np_snake_init(&g_s); g_inited = true; }

    lv_obj_t *top = np_box(c);
    lv_obj_set_size(top, lv_pct(100), 18);
    lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    sn_score = np_label(top, "SCORE  000", NP_F_XS, NP_C_T2);
    np_label(top, "16 x 18", NP_F_XS, NP_C_T3);

    /* board */
    lv_obj_t *board = np_card(c);
    lv_obj_set_size(board, lv_pct(100), NP_SNAKE_H * CELL + 6);
    lv_obj_set_style_pad_all(board, 3, 0);
    lv_obj_set_flex_align(board, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    sn_grid = np_box(board);
    lv_obj_set_size(sn_grid, NP_SNAKE_W * CELL, NP_SNAKE_H * CELL);
    lv_obj_set_flex_flow(sn_grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(sn_grid, 0, 0);
    lv_obj_set_style_pad_column(sn_grid, 0, 0);
    for (int i = 0; i < NP_SNAKE_W * NP_SNAKE_H; i++) {
        lv_obj_t *o = np_box(sn_grid);
        lv_obj_set_size(o, CELL - 1, CELL - 1);
        lv_obj_set_style_radius(o, 3, 0);
        sn_cell_color(o, NP_C_PANEL2, LV_OPA_40);
    }

    /* game-over overlay sits on the board, above the cells */
    sn_over = lv_obj_create(board);
    lv_obj_remove_style_all(sn_over);
    lv_obj_set_size(sn_over, lv_pct(100), 92);
    lv_obj_set_style_bg_color(sn_over, lv_color_hex(NP_C_PANEL), 0);
    lv_obj_set_style_bg_opa(sn_over, LV_OPA_90, 0);
    lv_obj_set_style_radius(sn_over, 12, 0);
    lv_obj_set_style_border_width(sn_over, 1, 0);
    lv_obj_set_style_border_color(sn_over, lv_color_hex(NP_C_LINE), 0);
    lv_obj_set_flex_flow(sn_over, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(sn_over, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(sn_over, "Game over", NP_F_B, NP_C_T1);
    lv_obj_t *again = np_btn(sn_over, "Play again", true);
    lv_obj_set_size(again, 132, 34);
    lv_obj_set_style_text_font(again, NP_F_XS, 0);
    lv_obj_add_event_cb(again, sn_restart_cb, LV_EVENT_CLICKED, NULL);

    /* d-pad */
    lv_obj_t *pad = np_box(c);
    lv_obj_set_size(pad, lv_pct(100), 94);
    lv_obj_set_flex_flow(pad, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(pad, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(pad, 4, 0);
    sn_key(pad, LV_SYMBOL_UP, NP_DIR_UP);
    lv_obj_t *mid = np_box(pad);
    lv_obj_set_size(mid, LV_SIZE_CONTENT, 30);
    lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(mid, 10, 0);
    sn_key(mid, LV_SYMBOL_LEFT, NP_DIR_LEFT);
    lv_obj_t *rst = sn_key(mid, LV_SYMBOL_REFRESH, -1);
    lv_obj_add_event_cb(rst, sn_restart_cb, LV_EVENT_CLICKED, NULL);
    sn_key(mid, LV_SYMBOL_RIGHT, NP_DIR_RIGHT);
    sn_key(pad, LV_SYMBOL_DOWN, NP_DIR_DOWN);

    if (!g_step) g_step = lv_timer_create(sn_step_cb, np_snake_speed_ms(&g_s), NULL);
    lv_timer_resume(g_step);
    sn_paint();
}
