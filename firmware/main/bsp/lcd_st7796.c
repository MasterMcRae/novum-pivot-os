/**
 * ST7796U on an 8-bit 8080 (i80) bus — 320 x 480 RGB565.
 * ESP-IDF ships no st7796 panel driver, so init is a vendor sequence on top of
 * esp_lcd's i80 bus. Two things are easy to get wrong here and both were:
 *   · the 8-bit bus needs byte-swapped RGB565 (`swap_color_bytes`);
 *   · tx_color is a DMA transfer, so flush must wait for on_color_trans_done
 *     instead of reporting the frame as sent the moment it is queued.
 * If the first board shows shift / tear, drop pclk_hz to 30 MHz before code.
 */
#include "bsp.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_io_i80.h"
#include "esp_log.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

static const char *TAG = "lcd";
static esp_lcd_panel_io_handle_t s_io;
static SemaphoreHandle_t s_frame_done;
static int s_w, s_h;

typedef struct { uint8_t cmd; uint8_t data[16]; uint8_t len; uint16_t delay_ms; } seq_t;

static const seq_t INIT[] = {
    { 0x01, {0}, 0, 120 },              /* software reset */
    { 0x11, {0}, 0, 120 },              /* sleep out */
    { 0xF0, {0xC3}, 1, 0 },
    { 0xF0, {0x96}, 1, 0 },
    { 0x36, {0x48}, 1, 0 },             /* MADCTL: MX + BGR */
    { 0x3A, {0x55}, 1, 0 },             /* 16 bpp */
    { 0xB4, {0x01}, 1, 0 },             /* inversion control */
    { 0xB6, {0x80, 0x02, 0x3B}, 3, 0 }, /* porch */
    { 0xE8, {0x40, 0x8A, 0x00, 0x00, 0x29, 0x19, 0xA5, 0x33}, 8, 0 },
    { 0xC1, {0x06}, 1, 0 },
    { 0xC2, {0xA7}, 1, 0 },
    { 0xC5, {0x18}, 1, 0 },
    { 0xE0, {0xF0, 0x09, 0x0B, 0x06, 0x04, 0x15, 0x2F, 0x54,
             0x42, 0x3C, 0x17, 0x14, 0x18, 0x1B}, 14, 0 },
    { 0xE1, {0xE0, 0x09, 0x0B, 0x06, 0x04, 0x03, 0x2B, 0x43,
             0x42, 0x3B, 0x16, 0x14, 0x17, 0x1B}, 14, 0 },
    { 0xF0, {0x3C}, 1, 0 },
    { 0xF0, {0x69}, 1, 0 },
    { 0x13, {0}, 0, 0 },                /* normal display mode */
    { 0x29, {0}, 0, 60 },               /* display on */
};

static bool IRAM_ATTR on_color_done(esp_lcd_panel_io_handle_t io,
                                    esp_lcd_panel_io_event_data_t *ed, void *ctx)
{
    (void)io; (void)ed; (void)ctx;
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_frame_done, &woken);
    return woken == pdTRUE;
}

esp_err_t bsp_display_init(const np_board_t *b)
{
    s_w = b->width; s_h = b->height;

    s_frame_done = xSemaphoreCreateBinary();
    if (!s_frame_done) return ESP_ERR_NO_MEM;

    esp_lcd_i80_bus_handle_t bus = NULL;
    esp_lcd_i80_bus_config_t buscfg = {
        .dc_gpio_num = b->lcd.dc,
        .wr_gpio_num = b->lcd.wr,
        .clk_src = LCD_CLK_SRC_PLL160M,
        .bus_width = 8,
        .max_transfer_bytes = s_w * 40 * sizeof(uint16_t),
        .data_gpio_nums = { b->lcd.d0, b->lcd.d1, b->lcd.d2, b->lcd.d3,
                            b->lcd.d4, b->lcd.d5, b->lcd.d6, b->lcd.d7 },
        .dma_burst_size = 64,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_i80_bus(&buscfg, &bus), TAG, "i80 bus");

    esp_lcd_panel_io_i80_config_t io = {
        .cs_gpio_num = b->lcd.cs,
        .pclk_hz = b->pclk_hz,
        .trans_queue_depth = 10,
        .dc_levels = { .dc_idle_level = 0, .dc_cmd_level = 0,
                       .dc_dummy_level = 0, .dc_data_level = 1 },
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .flags.swap_color_bytes = 1,     /* 8-bit bus, RGB565 arrives little-endian */
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i80(bus, &io, &s_io), TAG, "panel io");

    esp_lcd_panel_io_callbacks_t cbs = { .on_color_trans_done = on_color_done };
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_register_event_callbacks(s_io, &cbs, NULL),
                        TAG, "io callbacks");

    gpio_config_t rst = { .pin_bit_mask = 1ULL << b->lcd.rst, .mode = GPIO_MODE_OUTPUT };
    ESP_RETURN_ON_ERROR(gpio_config(&rst), TAG, "rst gpio");
    gpio_set_level(b->lcd.rst, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(b->lcd.rst, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    for (size_t i = 0; i < sizeof(INIT) / sizeof(INIT[0]); i++) {
        ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(s_io, INIT[i].cmd,
                            INIT[i].len ? INIT[i].data : NULL, INIT[i].len), TAG, "init cmd");
        if (INIT[i].delay_ms) vTaskDelay(pdMS_TO_TICKS(INIT[i].delay_ms));
    }

    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0, .freq_hz = 20000, .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&t), TAG, "ledc timer");
    ledc_channel_config_t c = {
        .gpio_num = b->lcd.bl, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0, .duty = 0, .hpoint = 0,
    };
    ESP_RETURN_ON_ERROR(ledc_channel_config(&c), TAG, "ledc channel");
    bsp_lcd_backlight(80);

    ESP_LOGI(TAG, "st7796 %dx%d @ %u Hz", s_w, s_h, (unsigned)b->pclk_hz);
    return ESP_OK;
}

void bsp_lcd_backlight(uint8_t percent)
{
    uint32_t duty = (1023u * (percent > 100 ? 100 : percent)) / 100u;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

esp_err_t bsp_lcd_draw(int x1, int y1, int x2, int y2, const void *px)
{
    uint8_t ca[4] = { (uint8_t)(x1 >> 8), (uint8_t)(x1 & 0xFF),
                      (uint8_t)((x2 - 1) >> 8), (uint8_t)((x2 - 1) & 0xFF) };
    uint8_t ra[4] = { (uint8_t)(y1 >> 8), (uint8_t)(y1 & 0xFF),
                      (uint8_t)((y2 - 1) >> 8), (uint8_t)((y2 - 1) & 0xFF) };
    esp_err_t err = esp_lcd_panel_io_tx_param(s_io, 0x2A, ca, 4);
    if (err == ESP_OK) err = esp_lcd_panel_io_tx_param(s_io, 0x2B, ra, 4);
    if (err != ESP_OK) return err;

    size_t bytes = (size_t)(x2 - x1) * (size_t)(y2 - y1) * 2;
    err = esp_lcd_panel_io_tx_color(s_io, 0x2C, px, bytes);
    if (err != ESP_OK) return err;

    /* the DMA owns the buffer until the panel finishes: block, don't lie */
    if (xSemaphoreTake(s_frame_done, pdMS_TO_TICKS(200)) != pdTRUE) {
        ESP_LOGW(TAG, "frame timeout %d..%d", y1, y2);
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}
