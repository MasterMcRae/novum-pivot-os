/**
 * GT911 capacitive touch on the shared I2C bus (SDA 39 / SCL 40, addr 0x5D).
 * INT is polled; the panel latches new coordinates in buffer 0x814E.
 */
#include "bsp.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "touch";
static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;

static esp_err_t rd(uint16_t reg, uint8_t *buf, size_t n)
{
    uint8_t r[2] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF) };
    return i2c_master_transmit_receive(s_dev, r, 2, buf, n, pdMS_TO_TICKS(20));
}

static esp_err_t wr16(uint16_t reg, uint8_t v)
{
    uint8_t b[3] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF), v };
    return i2c_master_transmit(s_dev, b, 3, pdMS_TO_TICKS(20));
}

static void touch_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    uint8_t st = 0;
    if (rd(0x814E, &st, 1) != ESP_OK) { data->state = LV_INDEV_STATE_RELEASED; return; }
    data->continue_reading = false;
    if (st & 0x80) {
        uint8_t pts = st & 0x0F;
        if (pts > 0) {
            uint8_t buf[6];
            if (rd(0x8150, buf, 6) == ESP_OK) {
                int16_t x = (int16_t)(buf[0] | (buf[1] << 8));
                int16_t y = (int16_t)(buf[2] | (buf[3] << 8));
                if (x >= 0 && x < 320 && y >= 0 && y < 480) {
                    data->point.x = x;
                    data->point.y = y;
                    data->state = LV_INDEV_STATE_PRESSED;
                } else {
                    data->state = LV_INDEV_STATE_RELEASED;
                }
            }
        } else {
            data->state = LV_INDEV_STATE_RELEASED;
        }
        wr16(0x814E, 0);            /* clear the status register */
        data->continue_reading = (pts > 1);   /* never busy-loop on release */
    }
}

esp_err_t bsp_touch_init(const np_board_t *b, lv_indev_t **out)
{
    i2c_master_bus_config_t bus = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = b->i2c.sda,
        .scl_io_num = b->i2c.scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus, &s_bus), TAG, "i2c bus");

    i2c_device_config_t dev = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = b->touch.addr,
        .scl_speed_hz = b->i2c.hz,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(s_bus, &dev, &s_dev), TAG, "gt911");

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_read);
    *out = indev;
    ESP_LOGI(TAG, "gt911 ready at 0x%02X", b->touch.addr);
    return ESP_OK;
}
