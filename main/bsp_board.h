#ifndef __BSP_BOARD_H__
#define __BSP_BOARD_H__

#include "esp_err.h"
#include "esp_log.h"
#include <stdint.h>
#include "driver/i2c_master.h"

esp_err_t board_i2c_init(void);
i2c_master_bus_handle_t board_get_i2c_bus(void);

#endif