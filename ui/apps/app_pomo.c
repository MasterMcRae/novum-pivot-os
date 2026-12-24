/** Pomodoro app: ring countdown, phase switching, session counter. */
#include "ui.h"
#include "ui_theme.h"
#include "core.h"
#include <stdio.h>

static np_pomo_t g_p;
static bool      g_inited;

static lv_obj_t *pm_big, *pm_phase, *pm_ring, *pm_done, *pm_btn;

void np_pm_format(char *out, size_t n, int sec) { np_pomo_clock(out, n, sec); }

static void pm_paint(void)
{
    char b[16];
    if (pm_big && lv_obj_is_valid(pm_big)) {
        np_pomo_clock(b, sizeof(b), g_p.left);
        lv_label_set_text(pm_big, b);
    }
    if (pm_phase && lv_obj_is_valid(pm_phase))
        lv_label_set_text(pm_phase, np_t(np_pomo_phase_name(g_p.phase)));
    if (pm_done && lv_obj_is_valid(pm_done)) {
        snprintf(b, sizeof(b), np_t("%d done today"), g_p.done);
        lv_label_set_text(pm_done, b);
    }
    if (pm_btn && lv_obj_is_valid(pm_btn)) {
        lv_obj_t *l = lv_obj_get_child(pm_btn, 0);
        if (l) lv_label_set_text(l, np_t(g_p.running ? "Pause" : "Start"));
    }
    if (pm_ring && lv_obj_is_valid(pm_ring)) {
        int total = np_pomo_total(&g_p);
        int pct = total > 0 ? ((total - g_p.left) * 100) / total : 0;
        lv_arc_set_value(pm_ring, pct);
    }
}

static void pm_tick_cb(lv_timer_t *t)
{
    LV_UNUSED(t);
    if (!g_p.running) return;
    np_pomo_tick(&g_p);
    pm_paint();
}

static void pm_toggle_cb(lv_event_t *e) { LV_UNUSED(e); np_pomo_toggle(&g_p); pm_paint(); }
static void pm_skip_cb(lv_event_t *e)   { LV_UNUSED(e); np_pomo_skip(&g_p);   pm_paint(); }
static void pm_reset_cb(lv_event_t *e)  { LV_UNUSED(e); np_pomo_reset(&g_p);  pm_paint(); }

static void pm_preset_cb(lv_event_t *e)
{
    int m = (int)(intptr_t)lv_event_get_user_data(e);
    g_p.work_s = m * 60;
    g_p.left = np_pomo_total(&g_p);
    g_p.running = false;
    pm_paint();
}

void app_pomo(lv_obj_t *c)
{
    if (!g_inited) { np_pomo_init(&g_p); g_inited = true; }

    /* ring + big clock */
    lv_obj_t *hero = np_card(c);
    lv_obj_set_size(hero, lv_pct(100), 188);
    lv_obj_set_style_pad_all(hero, 0, 0);

    lv_obj_t *inner = np_box(hero);
    lv_obj_set_size(inner, lv_pct(100), lv_pct(100));

    pm_ring = lv_arc_create(inner);
    lv_obj_set_size(pm_ring, 140, 140);
    lv_arc_set_rotation(pm_ring, 270);
    lv_arc_set_bg_angles(pm_ring, 0, 360);
    lv_arc_set_range(pm_ring, 0, 100);
    lv_arc_set_value(pm_ring, 0);
    lv_obj_remove_style(pm_ring, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(pm_ring, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_width(pm_ring, 10, LV_PART_MAIN);
    lv_obj_set_style_arc_color(pm_ring, lv_color_hex(NP_C_PANEL2), LV_PART_MAIN);
    lv_obj_set_style_arc_width(pm_ring, 10, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(pm_ring, lv_color_hex(NP_C_ACC2), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(pm_ring, true, LV_PART_INDICATOR);
    lv_obj_align(pm_ring, LV_ALIGN_CENTER, 0, 0);

    pm_big = np_label(inner, "25:00", NP_F_H1, NP_C_T1);
    lv_obj_align(pm_big, LV_ALIGN_CENTER, 0, -14);
    pm_phase = np_label(inner, np_pomo_phase_name(g_p.phase), NP_F_XS, NP_C_T3);
    lv_obj_align(pm_phase, LV_ALIGN_CENTER, 0, 22);

    /* controls */
    lv_obj_t *btns = np_box(c);
    lv_obj_set_size(btns, lv_pct(100), NP_NAV_H);
    lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(btns, 8, 0);

    pm_btn = np_btn(btns, "Start", true);
    lv_obj_set_flex_grow(pm_btn, 1);
    lv_obj_add_event_cb(pm_btn, pm_toggle_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *sk = np_btn(btns, "Skip", false);
    lv_obj_set_width(sk, 72);
    lv_obj_add_event_cb(sk, pm_skip_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *rs = np_btn(btns, "Reset", false);
    lv_obj_set_width(rs, 72);
    lv_obj_add_event_cb(rs, pm_reset_cb, LV_EVENT_CLICKED, NULL);

    /* presets */
    np_sect(c, "FOCUS LENGTH");
    lv_obj_t *row = np_box(c);
    lv_obj_set_size(row, lv_pct(100), 40);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 6, 0);
    const int   mins[] = {15, 25, 45, 60};
    for (int i = 0; i < 4; i++) {
        char lab[8];
        snprintf(lab, sizeof(lab), "%d", mins[i]);
        lv_obj_t *b = np_btn(row, lab, false);
        lv_obj_set_flex_grow(b, 1);
        lv_obj_set_height(b, 38);
        lv_obj_set_style_text_font(b, NP_F_S, 0);
        lv_obj_add_event_cb(b, pm_preset_cb, LV_EVENT_CLICKED, (void *)(intptr_t)mins[i]);
    }

    np_sect(c, "SESSION");
    lv_obj_t *sum = np_card(c);
    lv_obj_set_width(sum, lv_pct(100));
    pm_done = np_lbl_fill(sum, "", NP_F_S, NP_C_T2);
    lv_obj_t *tip = np_lbl_fill(sum, "Every 4 focus sessions earn a long break.",
                                NP_F_XS, NP_C_T3);
    lv_label_set_long_mode(tip, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(tip, lv_pct(100));

    static lv_timer_t *pt;
    if (!pt) pt = lv_timer_create(pm_tick_cb, 1000, NULL);
    pm_paint();
}
