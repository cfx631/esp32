#include <stdio.h>
#include "bsp_board.h"
#include "tca9555_driver.h"
#include "lcd_driver.h"
#include "lvgl_driver.h"
#include "es8311_driver.h"
#include "es7210_driver.h"
#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

static const char *TAG = "main";

void app_main(void)
{
    #if 0
    display_init();

    lvgl_driver_init();

     // 4. 用 LVGL 画一个标签
    if (lvgl_port_lock(-1)) {   // -1 表示一直等到拿到锁
        lv_obj_t *label = lv_label_create(lv_scr_act());  // 在当前屏幕创建一个标签
        ESP_LOGI("LVGL", "create label");
        lv_label_set_text(label, "Hello LVGL!");          // 设置文字
        lv_obj_center(label);                             // 居中
        lvgl_port_unlock();
    }

    // 5. 主任务可以空转或做别的事，LVGL 刷新由 lvgl_port 内部任务负责
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    #endif
    ESP_ERROR_CHECK(board_i2c_init());
    tca9555_driver_init();
    printf("i2s es8311 codec example start\n-----------------------------\n");
    /* Initialize i2s peripheral */
    if (i2s_driver_init() != ESP_OK) {
        ESP_LOGE(TAG, "i2s driver init failed");
        abort();
    } else {
        ESP_LOGI(TAG, "i2s driver init success");
    }

    if (es7210_codec_init() != ESP_OK) {
        ESP_LOGE(TAG, "es7210 codec init failed");
        abort();
    } else {
        ESP_LOGI(TAG, "es7210 codec init success");
    }

    /* Initialize i2c peripheral and config es8311 codec by i2c */
    if (es8311_codec_init() != ESP_OK) {
        ESP_LOGE(TAG, "es8311 codec init failed");
        abort();
    } else {
        ESP_LOGI(TAG, "es8311 codec init success");
    }
    xTaskCreate(i2s_echo, "i2s_echo", 8192, NULL, 5, NULL);
}
