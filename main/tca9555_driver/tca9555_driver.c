#include "tca9555_driver.h"
#include "driver/i2c_master.h"

#include "esp_io_expander_tca95xx_16bit.h"

esp_io_expander_handle_t io_expander = NULL;

void tca9555_driver_init(void)
{
    i2c_master_bus_handle_t i2c_handle = board_get_i2c_bus();
    assert(i2c_handle);
    /* 2. 创建 TCA9555 组件句柄
     *    这里使用地址宏 ESP_IO_EXPANDER_I2C_TCA9555_ADDRESS_00
     *    （对应 A2/A1/A0 = 0/0/0 的硬件地址配置）
     */
    
    ESP_ERROR_CHECK(esp_io_expander_new_i2c_tca95xx_16bit(
                        i2c_handle,
                        ESP_IO_EXPANDER_I2C_TCA9555_ADDRESS_000,
                        &io_expander));

    /* 3. 打印所有引脚当前状态（可选） */
    //esp_io_expander_print_state(io_expander);

    /* 4. 示例：把 PIN0 和 PIN1 配置为输出并拉低 */
    ESP_ERROR_CHECK(esp_io_expander_set_dir(
                        io_expander,
                        IO_EXPANDER_PIN_NUM_0 | IO_EXPANDER_PIN_NUM_1 | IO_EXPANDER_PIN_NUM_5 | IO_EXPANDER_PIN_NUM_6 |IO_EXPANDER_PIN_NUM_8,
                        IO_EXPANDER_OUTPUT));
    /*
    ESP_ERROR_CHECK(esp_io_expander_set_level(
                        io_expander,
                        IO_EXPANDER_PIN_NUM_0 | IO_EXPANDER_PIN_NUM_1,
                        0));
         
    */     

    /* 5. 示例：把 PIN2 和 PIN3 配置为输入并读取电平 */
    //uint32_t pin_levels = 0;
    ESP_ERROR_CHECK(esp_io_expander_set_dir(
                        io_expander,
                        IO_EXPANDER_PIN_NUM_2 | IO_EXPANDER_PIN_NUM_9 | IO_EXPANDER_PIN_NUM_10 | IO_EXPANDER_PIN_NUM_11,
                        IO_EXPANDER_INPUT));
    /*
    ESP_ERROR_CHECK(esp_io_expander_get_level(
                        io_expander,
                        IO_EXPANDER_PIN_NUM_2 | IO_EXPANDER_PIN_NUM_3,
                        &pin_levels));
    */
    // 之后可以根据 pin_levels 做逻辑处理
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
         printf("EXIO level Read err!!\r\n");
    }
    bool bitStatus = state & pin;
    return bitStatus;
}




