/** AXP2101 PMIC — rails + battery gauge. Only the DCDC/ALDO enable path is v1-critical. */
#include "bsp.h"
#include "esp_log.h"

static const char *TAG = "pmic";

esp_err_t bsp_pmic_init(const np_board_t *b)
{
    ESP_LOGW(TAG, "axp2101 init: enable DCDC1 3V3, ALDO1 1V8, ALDO2 2V8 (stub, verify on hardware)");
    (void)b;
    return ESP_OK;
}
