#include "board_profile.h"
#include "cJSON.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

extern const uint8_t board_json_start[] asm("_binary_board_json_start");
extern const uint8_t board_json_end[]   asm("_binary_board_json_end");

static const char *TAG = "board";
static char s_board_id[40];

static cJSON *obj(cJSON *parent, const char *k)
{
    return parent ? cJSON_GetObjectItem(parent, k) : NULL;
}

static int num(cJSON *o, const char *k, int def)
{
    cJSON *v = obj(o, k);
    return cJSON_IsNumber(v) ? v->valueint : def;
}

bool np_board_load(np_board_t *b)
{
    memset(b, 0, sizeof(*b));
    cJSON *root = cJSON_ParseWithLength((const char *)board_json_start,
                                        board_json_end - board_json_start);
    if (!root) {
        ESP_LOGE(TAG, "board.json parse failed");
        return false;
    }

    cJSON *d = obj(root, "display");
    if (!d) { ESP_LOGE(TAG, "board.json has no display block"); cJSON_Delete(root); return false; }

    cJSON *p = obj(d, "pins");
    b->lcd.d0 = num(p, "d0", -1); b->lcd.d1 = num(p, "d1", -1);
    b->lcd.d2 = num(p, "d2", -1); b->lcd.d3 = num(p, "d3", -1);
    b->lcd.d4 = num(p, "d4", -1); b->lcd.d5 = num(p, "d5", -1);
    b->lcd.d6 = num(p, "d6", -1); b->lcd.d7 = num(p, "d7", -1);
    b->lcd.wr = num(p, "wr", -1); b->lcd.cs = num(p, "cs", -1);
    b->lcd.dc = num(p, "dc", -1); b->lcd.rst = num(p, "rst", -1);
    b->lcd.bl = num(p, "backlight", -1);
    b->width = (uint16_t)num(d, "width", 320);
    b->height = (uint16_t)num(d, "height", 480);
    b->pclk_hz = (uint32_t)num(d, "pclk_hz", 40000000);
    b->invert = cJSON_IsTrue(obj(d, "invert"));

    if (b->lcd.wr < 0 || b->lcd.cs < 0 || b->lcd.dc < 0) {
        ESP_LOGE(TAG, "display pins incomplete, refusing to light a random bus");
        cJSON_Delete(root);
        return false;
    }

    cJSON *i2c = obj(root, "i2c");
    b->i2c.sda = num(i2c, "sda", -1);
    b->i2c.scl = num(i2c, "scl", -1);
    b->i2c.hz = (uint32_t)num(i2c, "hz", 400000);

    cJSON *t = obj(root, "touch");
    b->touch.int_pin = num(t, "int", -1);
    b->touch.rst = num(t, "rst", -1);
    const char *addr = cJSON_GetStringValue(obj(t, "addr"));
    b->touch.addr = (uint16_t)(addr ? strtol(addr, NULL, 16) : 0x5D);

    cJSON *i2s = obj(obj(root, "audio"), "i2s");
    b->i2s.bclk = num(i2s, "bclk", -1); b->i2s.ws = num(i2s, "ws", -1);
    b->i2s.dout = num(i2s, "dout", -1); b->i2s.din = num(i2s, "din", -1);

    cJSON *sd = obj(obj(root, "storage"), "sdio");
    b->sd.clk = num(sd, "clk", -1); b->sd.cmd = num(sd, "cmd", -1); b->sd.d0 = num(sd, "d0", -1);

    cJSON *k = obj(root, "keys");
    b->key.boot = num(k, "boot", 0); b->key.user = num(k, "user", -1);
    b->rgb_led = num(obj(root, "led"), "rgb", -1);

    /* cJSON_Delete frees the string, so keep our own copy: the old code left
     * board_id dangling and the first ESP_LOGI after load printed garbage. */
    const char *id = cJSON_GetStringValue(obj(root, "board"));
    snprintf(s_board_id, sizeof(s_board_id), "%s", id ? id : "unknown");
    b->board_id = s_board_id;

    ESP_LOGI(TAG, "profile %s  %ux%u  lcd wr=%d cs=%d dc=%d",
             b->board_id, b->width, b->height, b->lcd.wr, b->lcd.cs, b->lcd.dc);
    cJSON_Delete(root);
    return true;
}
