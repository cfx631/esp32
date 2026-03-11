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
#include "audio_player.h"


static const char *TAG = "main";

void player_event_callback(audio_player_state_t state, void *user_data)
{
    switch (state) {
        case AUDIO_PLAYER_STATE_PLAYING:
            ESP_LOGI("APP", "播放开始");
            break;
        case AUDIO_PLAYER_STATE_PAUSED:
            ESP_LOGI("APP", "播放暂停");
            break;
        case AUDIO_PLAYER_STATE_STOPPED:
            ESP_LOGI("APP", "播放停止");
            break;
        default:
            break;
    }
}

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

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(board_i2c_init());
    tca9555_driver_init();

    // ========== 修改：添加SD卡初始化错误检查 ==========
    ESP_LOGI(TAG, "Initializing SD card...");
    esp_err_t sd_ret = esp_sdcard_init("/sdcard", 10);
    if (sd_ret != ESP_OK) {
        ESP_LOGE(TAG, "SD card initialization failed: %s", esp_err_to_name(sd_ret));
        ESP_LOGE(TAG, "Please check:");
        ESP_LOGE(TAG, "  1. SD card is inserted");
        ESP_LOGE(TAG, "  2. SD card format is FAT32");
        ESP_LOGE(TAG, "  3. SD card pins are connected correctly");
        abort();
    }
    ESP_LOGI(TAG, "SD card initialized successfully");
    // ========== 修改结束 ==========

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
//    xTaskCreate(i2s_echo, "i2s_echo", 8192, NULL, 5, NULL);
    // 初始化音频播放器
    audio_player_init();

    // 注册回调（可选）
    audio_player_register_callback(player_event_callback, NULL);

    // 播放WAV文件
    audio_player_play("/sdcard/test.wav");

    // 设置音量
    audio_player_set_volume(80);

    // 主循环
    while (1) {
        // 打印播放进度
        uint32_t current = audio_player_get_current_time();
        uint32_t duration = audio_player_get_duration();
        uint8_t progress = audio_player_get_progress();

        ESP_LOGI("APP", "播放进度: %lu/%lu秒 (%d%%)", current, duration, progress);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
