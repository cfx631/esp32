#include "es8311_driver.h"
#include "esp_err.h"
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
#include "esp_io_expander_tca95xx_16bit.h"
#include "tca9555_driver.h"


extern esp_codec_dev_handle_t es7210_dev;
esp_codec_dev_handle_t codec_handle=NULL;

static const char *TAG = "i2s_es8311";
/*
static const char err_reason[][30] = {"input param is invalid",
                                      "operation timeout"
                                     };
*/
static i2s_chan_handle_t tx_handle = NULL;
i2s_chan_handle_t rx_handle = NULL;

/* Import music file as buffer */

extern const uint8_t music_pcm_start[] asm("_binary_canon_pcm_start");
extern const uint8_t music_pcm_end[]   asm("_binary_canon_pcm_end");


static void test_play_canon_once(esp_codec_dev_handle_t codec_handle)
{
    const uint8_t *pcm_start = music_pcm_start;
    const uint8_t *pcm_end   = music_pcm_end;
    size_t pcm_size = pcm_end - pcm_start;

    ESP_LOGI(TAG, "Test play canon.pcm, size = %d bytes", (int)pcm_size);

    size_t offset = 0;
    while (offset < pcm_size) {
        size_t chunk = 1024;
        if (offset + chunk > pcm_size) {
            chunk = pcm_size - offset;
        }

        int ret = esp_codec_dev_write(codec_handle,
                                      pcm_start + offset,
                                      chunk);
        if (ret != ESP_CODEC_DEV_OK) {
            ESP_LOGE(TAG, "esp_codec_dev_write failed, ret=%d", ret);
            break;
        }
        offset += chunk;
    }

    ESP_LOGI(TAG, "Test play canon.pcm done");
}

esp_err_t es8311_codec_init(void)
{

    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = I2S_NUM,
        .rx_handle = NULL,        // ES8311是DAC，只用于播放，不需要rx_handle
        .tx_handle = tx_handle,
    };
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);
    assert(data_if);
    /* Initialize I2C peripheral */
    i2c_master_bus_handle_t i2c_bus_handle = board_get_i2c_bus();
    assert(i2c_bus_handle);

    /* Create control interface with I2C bus handle */
    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = I2C_NUM,
        .addr = ES8311_CODEC_DEFAULT_ADDR,
        .bus_handle = i2c_bus_handle,
    };
    const audio_codec_ctrl_if_t *ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);
    assert(ctrl_if);

    /* Create data interface with I2S bus handle */
  

    /* Create ES8311 interface handle */
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();
    assert(gpio_if);
    es8311_codec_cfg_t es8311_cfg = {
        .ctrl_if = ctrl_if,
        .gpio_if = gpio_if,
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC,
        .master_mode = false,
        .use_mclk = I2S_MCK_IO >= 0,
        .pa_pin = EXAMPLE_PA_CTRL_IO,
        .pa_reverted = false,
        .hw_gain = {
            .pa_voltage = 5.0,
            .codec_dac_voltage = 3.3,
        },
        .mclk_div = EXAMPLE_MCLK_MULTIPLE,
    };
    const audio_codec_if_t *es8311_if = es8311_codec_new(&es8311_cfg);
    assert(es8311_if);

    /* Create the top codec handle with ES8311 interface handle and data interface */
    esp_codec_dev_cfg_t dev_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,  // ES8311只用于输出（播放），不需要输入
        .codec_if = es8311_if,
        .data_if = data_if,
    };
    codec_handle = esp_codec_dev_new(&dev_cfg);
    assert(codec_handle);

    /* Specify the sample configurations and open the device */
    esp_codec_dev_sample_info_t sample_cfg = {
        .bits_per_sample = 16,  // 改为16位，与ES7210匹配
        .channel = 2,

        .sample_rate = EXAMPLE_SAMPLE_RATE,
    };

     // ★ 在这里先打开功放（TCA9555 的 IO8）
    Set_EXIO(IO_EXPANDER_PIN_NUM_8, 1);   // PA_CTRL = 1

    
    /* Set the initial volume and gain */
    if (esp_codec_dev_set_out_vol(codec_handle, EXAMPLE_VOICE_VOLUME) != ESP_CODEC_DEV_OK) {
        ESP_LOGE(TAG, "set output volume failed");
        // 打开失败时顺便关掉功放
        Set_EXIO(IO_EXPANDER_PIN_NUM_8, 0);
        return ESP_FAIL;
    }

    if (esp_codec_dev_open(codec_handle, &sample_cfg) != ESP_CODEC_DEV_OK) {
        ESP_LOGE(TAG, "Open codec device failed");
        // 打开失败时顺便关掉功放
        Set_EXIO(IO_EXPANDER_PIN_NUM_8, 0);
        return ESP_FAIL;
    }


//    test_play_canon_once(codec_handle);
    return ESP_OK;
}

esp_err_t i2s_driver_init(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true; // Auto clear the legacy data in the DMA buffer
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_handle, &rx_handle));
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(EXAMPLE_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_MCK_IO,
            .bclk = I2S_BCK_IO,
            .ws = I2S_WS_IO,
            .dout = I2S_DO_IO,
            .din = I2S_DI_IO,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    std_cfg.clk_cfg.mclk_multiple = EXAMPLE_MCLK_MULTIPLE;

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_handle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(rx_handle, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(tx_handle));
    ESP_ERROR_CHECK(i2s_channel_enable(rx_handle));
    return ESP_OK;
}
void i2s_echo(void *arg)
{
    uint8_t buf[EXAMPLE_RECV_BUF_SIZE];
    int read_count = 0;
    int success_count = 0;

    ESP_LOGI(TAG, "i2s_echo task started");

    // 先测试直接从I2S读取
    ESP_LOGI(TAG, "Testing direct I2S read...");
    size_t bytes_read = 0;
    esp_err_t ret = i2s_channel_read(rx_handle, buf, sizeof(buf), &bytes_read, 1000);
    if (ret == ESP_OK && bytes_read > 0) {
        ESP_LOGI(TAG, "Direct I2S read SUCCESS! bytes_read=%d", bytes_read);
    } else {
        ESP_LOGE(TAG, "Direct I2S read FAILED! ret=%d, bytes_read=%d", ret, bytes_read);
    }

    ESP_LOGI(TAG, "Using direct I2S API for echo (bypassing codec layer)");
    ESP_LOGI(TAG, "Speak into the microphone to hear echo...");

    // 直接使用I2S API进行回声
    while (1) {
        size_t bytes_read = 0;
        size_t bytes_written = 0;

        // 从麦克风读取
        esp_err_t ret = i2s_channel_read(rx_handle, buf, sizeof(buf), &bytes_read, 1000);
        if (ret != ESP_OK || bytes_read == 0) {
            read_count++;
            if (read_count % 100 == 0) {
                ESP_LOGE(TAG, "I2S read failed, ret=%d, bytes_read=%d (attempts: %d)", ret, bytes_read, read_count);
            }
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        success_count++;

        // 每100次检测一次音频电平
        if (success_count % 100 == 0) {
            int16_t *samples = (int16_t *)buf;
            int32_t sum = 0;
            int32_t max_val = 0;
            for (int i = 0; i < bytes_read / 2; i++) {
                int32_t val = abs(samples[i]);
                sum += val;
                if (val > max_val) max_val = val;
            }
            int32_t avg = sum / (bytes_read / 2);
            ESP_LOGI(TAG, "Audio level - avg: %ld, max: %ld, success: %d", avg, max_val, success_count);
        }

        if (success_count == 1) {
            ESP_LOGI(TAG, "First successful I2S read! bytes=%d", bytes_read);
        }

        // 可选：放大音频信号（增益2倍）
        int16_t *samples = (int16_t *)buf;
        for (int i = 0; i < bytes_read / 2; i++) {
            int32_t val = samples[i] * 2;  // 放大2倍
            // 防止溢出
            if (val > 32767) val = 32767;
            if (val < -32768) val = -32768;
            samples[i] = (int16_t)val;
        }

        // 写入到扬声器
        ret = i2s_channel_write(tx_handle, buf, bytes_read, &bytes_written, 1000);
        if (ret != ESP_OK || bytes_written != bytes_read) {
            ESP_LOGE(TAG, "I2S write failed, ret=%d, bytes_written=%d/%d", ret, bytes_written, bytes_read);
        }
    }
}

#if 0
void i2s_echo(void *args)
{
    int *mic_data = malloc(EXAMPLE_RECV_BUF_SIZE);
    if (!mic_data) {
        ESP_LOGE(TAG, "[echo] No memory for read data buffer");
        abort();
    }
    esp_err_t ret = ESP_OK;
    size_t bytes_read = 0;
    size_t bytes_write = 0;
    ESP_LOGI(TAG, "[echo] Echo start");

    while (1) {
        memset(mic_data, 0, EXAMPLE_RECV_BUF_SIZE);
        /* Read sample data from mic */
        ret = i2s_channel_read(rx_handle, mic_data, EXAMPLE_RECV_BUF_SIZE, &bytes_read, 1000);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "[echo] i2s read failed, %s", err_reason[ret == ESP_ERR_TIMEOUT]);
            abort();
        }
        /* Write sample data to earphone */
        ret = i2s_channel_write(tx_handle, mic_data, EXAMPLE_RECV_BUF_SIZE, &bytes_write, 1000);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "[echo] i2s write failed, %s", err_reason[ret == ESP_ERR_TIMEOUT]);
            abort();
        }
        if (bytes_read != bytes_write) {
            ESP_LOGW(TAG, "[echo] %d bytes read but only %d bytes are written", bytes_read, bytes_write);
        }
    }
    vTaskDelete(NULL);
}

#endif
