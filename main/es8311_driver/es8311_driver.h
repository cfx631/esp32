#ifndef __ES8311_DRIVER_H__
#define __ES8311_DRIVER_H__

#include "esp_err.h"

#include "sdkconfig.h"

/* Example configurations */
#define EXAMPLE_RECV_BUF_SIZE   (2400)
#define EXAMPLE_SAMPLE_RATE     (16000)
#define EXAMPLE_MCLK_MULTIPLE   (384) // If not using 24-bit data width, 256 should be enough
#define EXAMPLE_MCLK_FREQ_HZ    (EXAMPLE_SAMPLE_RATE * EXAMPLE_MCLK_MULTIPLE)
#define EXAMPLE_VOICE_VOLUME    85  // 增加播放音量从60到85
#define EXAMPLE_PA_CTRL_IO      -1



/* I2C port and GPIOs */
#define I2C_NUM         (0)
#define I2C_SCL_IO      GPIO_NUM_10
#define I2C_SDA_IO      GPIO_NUM_11

/* I2S port and GPIOs */
#define I2S_NUM         (1)
#define I2S_MCK_IO      GPIO_NUM_12
#define I2S_BCK_IO      GPIO_NUM_13
#define I2S_WS_IO       GPIO_NUM_14
#define I2S_DO_IO       GPIO_NUM_16
#define I2S_DI_IO       GPIO_NUM_15

esp_err_t i2s_driver_init(void);
esp_err_t es8311_codec_init(void);
void i2s_echo(void *args);

#if 0




#include "sdkconfig.h"

/* Example configurations */
#define EXAMPLE_RECV_BUF_SIZE   (2400)
#define EXAMPLE_SAMPLE_RATE     (16000)
#define EXAMPLE_MCLK_MULTIPLE   (384) // If not using 24-bit data width, 256 should be enough
#define EXAMPLE_MCLK_FREQ_HZ    (EXAMPLE_SAMPLE_RATE * EXAMPLE_MCLK_MULTIPLE)
#define EXAMPLE_VOICE_VOLUME    CONFIG_EXAMPLE_VOICE_VOLUME
#define EXAMPLE_PA_CTRL_IO      CONFIG_EXAMPLE_PA_CTRL_IO
#if CONFIG_EXAMPLE_MODE_ECHO
#define EXAMPLE_MIC_GAIN        CONFIG_EXAMPLE_MIC_GAIN
#endif

/* I2C port and GPIOs */
#define I2C_NUM         (0)
#define I2C_SCL_IO      GPIO_NUM_10
#define I2C_SDA_IO      GPIO_NUM_11

/* I2S port and GPIOs */
#define I2S_NUM         (0)
#define I2S_MCK_IO      GPIO_NUM_12
#define I2S_BCK_IO      GPIO_NUM_13
#define I2S_WS_IO       GPIO_NUM_14
#define I2S_DO_IO       GPIO_NUM_16
#define I2S_DI_IO       GPIO_NUM_15

esp_err_t i2s_driver_init(void);
esp_err_t es8311_codec_init(void);

#endif
#endif