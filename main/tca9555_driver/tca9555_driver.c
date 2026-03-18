#include "tca9555_driver.h"
#include "driver/i2c_master.h"

#include "esp_io_expander_tca95xx_16bit.h"

esp_io_expander_handle_t io_expander = NULL;

void tca9555_driver_init(void)
{
    i2c_master_bus_handle_t i2c_handle = board_get_i2c_bus();
    assert(i2c_handle);

    ESP_ERROR_CHECK(esp_io_expander_new_i2c_tca95xx_16bit(
                        i2c_handle,
                        ESP_IO_EXPANDER_I2C_TCA9555_ADDRESS_000,
                        &io_expander));

    // 配置输出引脚
    ESP_ERROR_CHECK(esp_io_expander_set_dir(
                        io_expander,
                        IO_EXPANDER_PIN_NUM_0 | IO_EXPANDER_PIN_NUM_1 | IO_EXPANDER_PIN_NUM_5 | IO_EXPANDER_PIN_NUM_6 |IO_EXPANDER_PIN_NUM_8,
                        IO_EXPANDER_OUTPUT));

    // 配置按键输入引脚
    ESP_ERROR_CHECK(esp_io_expander_set_dir(
                        io_expander,
                        IO_EXPANDER_PIN_NUM_2 | IO_EXPANDER_PIN_NUM_9 | IO_EXPANDER_PIN_NUM_10 | IO_EXPANDER_PIN_NUM_11,
                        IO_EXPANDER_INPUT));
}

void Set_EXIO(uint32_t pin,uint8_t state)
{
    esp_err_t err;
    err=esp_io_expander_set_level(io_expander,pin,state);
    if(err!=ESP_OK)
    {
        printf("EXIO level Set err!!\r\n");
    }
}


uint8_t Read_EXIO(uint32_t pin)
{
    esp_err_t err;
    uint32_t state=0;
    err=esp_io_expander_get_level(io_expander,pin,&state);
    if(err!=ESP_OK)
    {
         return 0;
    }
    // state 是所有引脚的位掩码，检查对应位
    // 高电平(1)=未按下，返回0；低电平(0)=按下，返回1
    return (state & pin) ? 0 : 1;
}




