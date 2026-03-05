#include "es7210_driver.h"
#if 1
#include "esp_codec_dev.h"  
#include <driver/i2s_std.h>
#include "driver/i2c_master.h"
#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "esp_codec_dev_defaults.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_vol.h"
#include "esp_check.h"
#include "es8311_driver.h"
#include "bsp_board.h"


#define ES7210_SEL_MIC1           (uint8_t)(1 << 0)
#define ES7210_SEL_MIC2           (uint8_t)(1 << 1)
#define ES7210_SEL_MIC3           (uint8_t)(1 << 2)
#define ES7210_SEL_MIC4           (uint8_t)(1 << 3)

#define ESP_CODEC_DEV_MAKE_CHANNEL_MASK(channel) ((uint16_t)1 << (channel))
#define RECORD_VOLUME   (42.0)  // 增加录音增益从30.0到42.0 dB

extern i2s_chan_handle_t rx_handle;
esp_codec_dev_handle_t es7210_dev=NULL;

esp_err_t es7210_codec_init(void)
{
    /* Initialize I2C peripheral */
    i2c_master_bus_handle_t i2c_bus_handle = board_get_i2c_bus();
    assert(i2c_bus_handle);

    audio_codec_i2s_cfg_t es7210_i2s_cfg = {
        .port = I2S_NUM,      // 你的 I2S 控制器号
        .rx_handle = rx_handle,
        .tx_handle = NULL,    // ES7210 只录音，不需要 TX
    };
    const audio_codec_data_if_t *es7210_data_if = audio_codec_new_i2s_data(&es7210_i2s_cfg);
    assert(es7210_data_if);

    audio_codec_i2c_cfg_t es7210_i2c_cfg = {
        .port = I2C_NUM,                   // 使用统一的 I2C_NUM 宏定义
        .addr = ES7210_CODEC_DEFAULT_ADDR, // ES7210 的 I2C 地址
        .bus_handle = i2c_bus_handle,      // 使用前面获取的 bus 句柄
    };
    const audio_codec_ctrl_if_t *es7210_ctrl_if = audio_codec_new_i2c_ctrl(&es7210_i2c_cfg);
    assert(es7210_ctrl_if);

   es7210_codec_cfg_t es7210_cfg = {
        .ctrl_if      = es7210_ctrl_if,   // 必填：控制接口
        .master_mode  = false,            // 一般做从机，由 I2S 提供 BCLK/WS/MCLK
        .mic_selected = ES7210_SEL_MIC1 | ES7210_SEL_MIC2,  // 只选择2个麦克风，匹配2通道配置
        .mclk_src     = ES7210_MCLK_FROM_PAD, // 或你需要的时钟源，按枚举定义选择
        //.mclk_div     = 256,              // 常见是 256（MCLK/LRCK），也可以按需要调整
    };
    const audio_codec_if_t *es7210_if = es7210_codec_new(&es7210_cfg);
    assert(es7210_if);

    esp_codec_dev_cfg_t es7210_dev_cfg = {
       .dev_type = ESP_CODEC_DEV_TYPE_IN, // 只输入
       .codec_if = es7210_if,
       .data_if = es7210_data_if,
    };
    es7210_dev = esp_codec_dev_new(&es7210_dev_cfg);
    assert(es7210_dev);

    esp_codec_dev_sample_info_t es7210_fs = {
        .sample_rate = EXAMPLE_SAMPLE_RATE,      // 例如 16000
        .channel = 2,                            // 2个麦克风对应2通道
        .bits_per_sample = 16,                   // 改为16位，更常见的配置
    };
    ESP_ERROR_CHECK(esp_codec_dev_open(es7210_dev, &es7210_fs));

    // 设置输入增益
    ESP_LOGI("ES7210", "Setting input gain to %.1f dB", RECORD_VOLUME);
    esp_codec_dev_set_in_gain(es7210_dev, RECORD_VOLUME);

    // 为每个通道单独设置增益
    esp_codec_dev_set_in_channel_gain(es7210_dev, ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0), RECORD_VOLUME);
    esp_codec_dev_set_in_channel_gain(es7210_dev, ESP_CODEC_DEV_MAKE_CHANNEL_MASK(1), RECORD_VOLUME);

    ESP_LOGI("ES7210", "ES7210 initialization completed");
    return ESP_OK;
}
#endif