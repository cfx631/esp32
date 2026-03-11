#ifndef __BSP_BOARD_H__
#define __BSP_BOARD_H__

#include "esp_err.h"
#include "esp_log.h"
#include <stdint.h>
#include "driver/i2c_master.h"
#include "driver/gpio.h"

// ========== 新增：SDMMC GPIO引脚定义 ==========
#define FUNC_SDMMC_EN   (1)
#define SDMMC_BUS_WIDTH (1)

#define GPIO_SDMMC_CLK  (GPIO_NUM_40)
#define GPIO_SDMMC_CMD  (GPIO_NUM_42)
#define GPIO_SDMMC_D0   (GPIO_NUM_41)
#define GPIO_SDMMC_D1   (GPIO_NUM_NC)
#define GPIO_SDMMC_D2   (GPIO_NUM_NC)
#define GPIO_SDMMC_D3   (GPIO_NUM_NC)
#define GPIO_SDMMC_DET  (GPIO_NUM_NC)
// ========== 新增结束 ==========

esp_err_t board_i2c_init(void);
i2c_master_bus_handle_t board_get_i2c_bus(void);
esp_err_t esp_sdcard_init(char *mount_point, size_t max_files);

#endif