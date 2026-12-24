/**
 * LVGL 9 port: RGB565 partial buffers in PSRAM, flushed straight to the i80 panel.
 * 40-line bands keep the DMA transfer short enough for a 60 fps launcher.
 */
#include "bsp.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include <string.h>

#define BAND_LINES 40

static const char *TAG = "lvgl";
static lv_display_t *s_disp;
static uint8_t *s_buf1, *s_buf2;

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px)
{
    /* bsp_lcd_draw returns only after the DMA transfer completed */
    esp_err_t err = bsp_lcd_draw(a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
    if (err != ESP_OK) ESP_LOGW(TAG, "flush %d,%d %dx%d failed: %s", a->x1, a->y1,
                                a->x2 - a->x1 + 1, a->y2 - a->y1 + 1, esp_err_to_name(err));
    lv_display_flush_ready(d);      /* must always fire, or LVGL stalls forever */
}

static uint32_t tick_cb(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void lvgl_task(void *arg)
{
    (void)arg;
    for (;;) {
        uint32_t wait = lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(wait > 10 ? 10 : (wait ? wait : 1)));
    }
}

esp_err_t np_lvgl_init(const np_board_t *b)
{
    lv_init();
    lv_tick_set_cb(tick_cb);

    size_t band = (size_t)b->width * BAND_LINES * sizeof(uint16_t);
    s_buf1 = heap_caps_malloc(band, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    s_buf2 = heap_caps_malloc(band, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_buf1 || !s_buf2) {
        ESP_LOGE(TAG, "no PSRAM for draw buffers");
        return ESP_ERR_NO_MEM;
    }

    s_disp = lv_display_create(b->width, b->height);
    lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(s_disp, flush_cb);
    lv_display_set_buffers(s_disp, s_buf1, s_buf2, band, LV_DISPLAY_RENDER_MODE_PARTIAL);

    xTaskCreatePinnedToCore(lvgl_task, "lvgl", 6144, NULL, 4, NULL, 1);
    ESP_LOGI(TAG, "display %ux%u rgb565, bands of %d lines", b->width, b->height, BAND_LINES);
    return ESP_OK;
}
