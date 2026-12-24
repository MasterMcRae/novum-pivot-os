#pragma once
#include "board_profile.h"
#include "esp_err.h"
#include "lvgl.h"

esp_err_t bsp_display_init(const np_board_t *b);
esp_err_t bsp_touch_init(const np_board_t *b, lv_indev_t **out);
esp_err_t bsp_pmic_init(const np_board_t *b);
esp_err_t bsp_audio_init(const np_board_t *b);

/* panel drawing used by the LVGL port */
esp_err_t bsp_lcd_draw(int x1, int y1, int x2, int y2, const void *px);
void bsp_lcd_backlight(uint8_t percent);
