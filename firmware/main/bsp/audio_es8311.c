/** ES8311 codec + NS4150B amp over I2S0. v1 boots silent; the mixer arrives with the audio service. */
#include "bsp.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "esp_check.h"

static const char *TAG = "audio";
static i2s_chan_handle_t s_tx;

esp_err_t bsp_audio_init(const np_board_t *b)
{
    i2s_chan_config_t cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ESP_RETURN_ON_ERROR(i2s_new_channel(&cfg, &s_tx, NULL), TAG, "i2s");

    i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = b->i2s.bclk, .ws = b->i2s.ws,
            .dout = b->i2s.dout, .din = b->i2s.din,
            .invert_flags = { false, false, false },
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx, &std), TAG, "i2s std");
    ESP_LOGI(TAG, "es8311 16 kHz mono, amp muted until the audio service starts");
    return ESP_OK;
}
