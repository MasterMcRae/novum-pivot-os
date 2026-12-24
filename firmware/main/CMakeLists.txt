idf_component_register(
    SRCS "main.c" "board_profile.c" "lvgl_port.c"
         "bsp/lcd_st7796.c" "bsp/touch_gt911.c" "bsp/pmic_axp2101.c" "bsp/audio_es8311.c"
    INCLUDE_DIRS "." "bsp"
    REQUIRES np_ui lvgl esp_lcd driver esp_driver_i2c esp_driver_i2s esp_driver_gpio
             esp_driver_sdmmc sdmmc json nvs_flash esp_timer
    EMBED_FILES "../../boards/v1_s3/board.json" "../../boards/v1_s3/peripheral.json")
