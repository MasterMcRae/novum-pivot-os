/**
 * Novum Pivot OS — V1 firmware entry.
 *
 * Boot order (see docs/architecture.md):
 *   board profile → display → touch → PMIC → audio → LVGL → UI shell
 * One foreground UI, no dynamic app loading yet: this drop proves the panel,
 * the touch path and the 320x480 interface language on real silicon.
 */
#include "board_profile.h"
#include "bsp.h"
#include "ui.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_check.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <time.h>
#include <stdlib.h>

esp_err_t np_lvgl_init(const np_board_t *b);

static const char *TAG = "main";

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    /* the UI clock reads time(); keep it on CST until SNTP lands */
    setenv("TZ", "CST-8", 1);
    tzset();

    np_board_t board;
    if (!np_board_load(&board)) {
        ESP_LOGE(TAG, "no board profile, halting");
        return;
    }

    ESP_ERROR_CHECK(bsp_display_init(&board));
    ESP_ERROR_CHECK(bsp_pmic_init(&board));
    ESP_ERROR_CHECK(bsp_audio_init(&board));

    lv_indev_t *touch = NULL;
    ESP_ERROR_CHECK(bsp_touch_init(&board, &touch));

    ESP_ERROR_CHECK(np_lvgl_init(&board));
    if (touch) lv_indev_set_display(touch, lv_display_get_default());

    ui_init();
    ESP_LOGI(TAG, "Novum Pivot OS up on %s", board.board_id);
}
