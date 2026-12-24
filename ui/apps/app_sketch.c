/** Sketch: draw on a canvas with a finger, three inks, undo-free clear. */
#include "ui.h"
#include "ui_theme.h"

#define SK_W 298
#define SK_H 252

static lv_obj_t   *sk_cv;
static lv_draw_buf_t *sk_buf;
static uint32_t    sk_ink = 0x57D6C4;
static int         sk_stroke = 3;
static bool        sk_erasing;
static bool        sk_drawing;
static lv_point_t  sk_last;

static void sk_clear(void)
{
    if (!sk_cv) return;
    lv_canvas_fill_bg(sk_cv, lv_color_hex(0x101920), LV_OPA_COVER);
}

static void sk_paint_dot(int x, int y, uint32_t col, int w)
{
    lv_layer_t layer;
    lv_canvas_init_layer(sk_cv, &layer);
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(col);
    d.bg_opa = LV_OPA_COVER;
    d.radius = w / 2;
    lv_area_t a = {x - w / 2, y - w / 2, x + w / 2, y + w / 2};
    lv_draw_rect(&layer, &d, &a);
    lv_canvas_finish_layer(sk_cv, &layer);
}

static void sk_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_indev_t *indev = lv_indev_active();
    if (!indev) return;
    lv_point_t p;
    lv_indev_get_point(indev, &p);
    lv_area_t a;
    lv_obj_get_coords(sk_cv, &a);
    int x = p.x - a.x1, y = p.y - a.y1;
    if (x < 0 || y < 0 || x >= SK_W || y >= SK_H) { sk_drawing = false; return; }

    if (code == LV_EVENT_PRESSED) {
        sk_drawing = true;
        sk_last = (lv_point_t){x, y};
        sk_paint_dot(x, y, sk_erasing ? 0x101920 : sk_ink, sk_stroke * 2);
    } else if (code == LV_EVENT_PRESSING && sk_drawing) {
        /* thick line from the last sample to the new one, as a chain of dots */
        int dx = x - sk_last.x, dy = y - sk_last.y;
        int steps = dx * dx + dy * dy;
        steps = steps > 400 ? 20 : 4;
        for (int i = 1; i <= steps; i++)
            sk_paint_dot(sk_last.x + dx * i / steps, sk_last.y + dy * i / steps,
                         sk_erasing ? 0x101920 : sk_ink, sk_stroke * 2);
        sk_last = (lv_point_t){x, y};
    } else if (code == LV_EVENT_RELEASED) {
        sk_drawing = false;
    }
}

static void sk_ink_cb(lv_event_t *e)
{
    sk_ink = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    sk_erasing = false;
}

static void sk_erase_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    sk_erasing = !sk_erasing;
}

static void sk_clear_cb(lv_event_t *e) { LV_UNUSED(e); sk_clear(); }

void app_sketch(lv_obj_t *c)
{
    lv_obj_t *head = np_box(c);
    lv_obj_set_size(head, lv_pct(100), 22);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    np_label(head, "Canvas 298 x 300", NP_F_XS, NP_C_T3);
    np_label(head, "Finger / stylus", NP_F_XS, NP_C_T3);

    lv_obj_t *wrap = np_card(c);
    lv_obj_set_size(wrap, lv_pct(100), SK_H + 16);
    lv_obj_set_style_pad_all(wrap, 8, 0);
    lv_obj_set_flex_align(wrap, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    sk_cv = lv_canvas_create(wrap);
    sk_buf = lv_draw_buf_create(SK_W, SK_H, LV_COLOR_FORMAT_ARGB8888, LV_STRIDE_AUTO);
    lv_canvas_set_draw_buf(sk_cv, sk_buf);
    lv_obj_set_size(sk_cv, SK_W, SK_H);
    lv_obj_set_style_radius(sk_cv, 10, 0);
    lv_obj_set_style_clip_corner(sk_cv, true, 0);
    sk_clear();
    lv_obj_add_flag(sk_cv, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(sk_cv, sk_event_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(sk_cv, sk_event_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(sk_cv, sk_event_cb, LV_EVENT_RELEASED, NULL);

    /* ink + tools */
    lv_obj_t *tools = np_box(c);
    lv_obj_set_size(tools, lv_pct(100), 44);
    lv_obj_set_flex_flow(tools, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(tools, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *inks = np_box(tools);
    lv_obj_set_size(inks, LV_SIZE_CONTENT, 40);
    lv_obj_set_flex_flow(inks, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(inks, 8, 0);
    const uint32_t cols[] = {0x57D6C4, 0xE6EDF3, 0xE0A458};
    for (int i = 0; i < 3; i++) {
        lv_obj_t *d = lv_obj_create(inks);
        lv_obj_remove_style_all(d);
        lv_obj_set_size(d, 34, 34);
        lv_obj_set_style_radius(d, 17, 0);
        lv_obj_set_style_bg_color(d, lv_color_hex(cols[i]), 0);
        lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(d, 2, 0);
        lv_obj_set_style_border_color(d, lv_color_hex(NP_C_LINE), 0);
        lv_obj_add_flag(d, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_ext_click_area(d, 6);
        lv_obj_add_event_cb(d, sk_ink_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)cols[i]);
    }

    lv_obj_t *er = np_btn(tools, "Erase", false);
    lv_obj_set_size(er, 74, 38);
    lv_obj_set_style_text_font(er, NP_F_XS, 0);
    lv_obj_add_event_cb(er, sk_erase_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cl = np_btn(tools, "Clear", false);
    lv_obj_set_size(cl, 74, 38);
    lv_obj_set_style_text_font(cl, NP_F_XS, 0);
    lv_obj_add_event_cb(cl, sk_clear_cb, LV_EVENT_CLICKED, NULL);
}
