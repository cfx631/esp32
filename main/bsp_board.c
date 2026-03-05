#include "bsp_board.h"

// board_i2c.c / board_i2c.h



static i2c_master_bus_handle_t g_i2c_bus = NULL;

esp_err_t board_i2c_init(void)
{
    if (g_i2c_bus) {
        return ESP_OK;  // 已经初始化过
    }

    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = GPIO_NUM_11,                 // 和你 TCA9555 / ES8311 共用的 SDA
        .scl_io_num = GPIO_NUM_10,                 // 共用的 SCL
        .clk_source = I2C_CLK_SRC_DEFAULT,
    };
    return i2c_new_master_bus(&bus_config, &g_i2c_bus);
}

i2c_master_bus_handle_t board_get_i2c_bus(void)
{
    return g_i2c_bus;
}