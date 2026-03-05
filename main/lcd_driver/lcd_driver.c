#include <stdio.h>

#include "lcd_driver.h"
#include "tca9555_driver.h"
#include "esp_io_expander.h"
#include "driver/ledc.h"
#include "esp_err.h"

#if 0
#include "esp_lcd_touch.h"
#include "esp_lv_adapter.h"      // esp_lvgl_adapter 头文件 [[LVGL适配示例](https://github.com/espressif/esp-iot-solution/blob/master/components/display/tools/esp_lvgl_adapter/README.md)]
#include "lvgl.h"
#include "lv_demos.h"

#include "jd9853_panel.h"        // 你自己写的 JD9853 驱动接口
#include "axs5106l_touch.h"      // 你自己写的 AXS5106L 驱动接口

#endif
static const char *TAG = "app_main";



/* 根据实际连线修改引脚（这里只是示例） */
#define LCD_SPI_HOST   SPI3_HOST


#define LCD_PIN_RST    39
#define LCD_PIN_BL     5

#define TOUCH_I2C_SCL  10
#define TOUCH_I2C_SDA  11
#define TOUCH_I2C_PORT I2C_NUM_0
#define TOUCH_INT_GPIO 3
#define TOUCH_RST_GPIO 4

esp_lcd_panel_handle_t panel_handle = NULL;     //面板本身的抽象，面向的是画图/控制显示的操作，而不是底层总线

esp_lcd_panel_io_handle_t panel_io_handle = NULL;   //IO层句柄，代表面板IO接口，也就是桌面通过总线把数据/命令发送出去

void lcd_reset(void)
{
    Set_EXIO(IO_EXPANDER_PIN_NUM_0,0);
    vTaskDelay(pdMS_TO_TICKS(10));
    Set_EXIO(IO_EXPANDER_PIN_NUM_0,1);
    vTaskDelay(pdMS_TO_TICKS(50));
}

#define EXAMPLE_LCD_GPIO_BL         (GPIO_NUM_5)

static uint8_t backlight = 0;
static ledc_channel_config_t ledc_channel;

#define Backlight_MAX           100   
#define LEDC_ResolutionRatio   LEDC_TIMER_13_BIT
#define LEDC_MAX_Duty          ((1 << LEDC_ResolutionRatio) - 1)

void Set_Backlight(uint8_t Light)
{   
    if(Light > Backlight_MAX) Light = Backlight_MAX;
    backlight = Light;
    ledc_set_duty(ledc_channel.speed_mode, ledc_channel.channel, backlight);
    ledc_update_duty(ledc_channel.speed_mode, ledc_channel.channel);

    if(Light > Backlight_MAX) Light = Backlight_MAX;
    uint16_t Duty = LEDC_MAX_Duty-(81*(Backlight_MAX-Light));
    if(Light == 0) 
        Duty = 0;
    ledc_set_duty(ledc_channel.speed_mode, ledc_channel.channel, Duty);
    ledc_update_duty(ledc_channel.speed_mode, ledc_channel.channel);
}



void Backlight_Init(void)
{
    ESP_LOGI("LCD_Driver", "Turn on LCD backlight");
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << EXAMPLE_LCD_GPIO_BL
    };
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

    ledc_timer_config_t ledc_timer = {
        .duty_resolution = LEDC_TIMER_13_BIT,
        .freq_hz = 5000,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    ledc_channel.channel    = LEDC_CHANNEL_0;
    ledc_channel.duty       = 0;
    ledc_channel.gpio_num   = EXAMPLE_LCD_GPIO_BL;
    ledc_channel.speed_mode = LEDC_LOW_SPEED_MODE;
    ledc_channel.timer_sel  = LEDC_TIMER_0;
    ledc_channel_config(&ledc_channel);
    ledc_fade_func_install(0);
    
    Set_Backlight(80);      //0~100    
}

#if 1
void display_init(void)
{
    //lcd_reset();
    //Backlight_Init();
    /* 1.1 初始化 SPI 总线（如果 JD9853 是 SPI/QSPI 接口；若是 RGB，请改用 rgb_panel 示例）[[SPI LCD+LVGL示例](https://github.com/espressif/esp-idf/blob/master/examples/peripherals/lcd/spi_lcd_touch/README.md)] */
    spi_bus_config_t buscfg = {
        .sclk_io_num = LCD_PIN_SCLK,
        .mosi_io_num = LCD_PIN_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * 40 * 2,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO));

    /* 1.2 创建 panel IO（SPI） */
    esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = LCD_PIN_CS,
        .dc_gpio_num = LCD_PIN_DC,
        .spi_mode = 0,
        .pclk_hz = 40 * 1000 * 1000,  // 根据 JD9853 手册调整
        .trans_queue_depth = 10,
        .on_color_trans_done = NULL,
        .user_ctx = NULL,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(
        LCD_SPI_HOST, &io_config, &panel_io_handle));

    /* 1.3 使用你实现的 JD9853 驱动创建 panel_handle
     *    这个接口的风格参考官方 ST7789 驱动：先 new_panel_xxx，再 reset/init/disp_on_off。[[SPI LCD+LVGL示例](https://github.com/espressif/esp-idf/blob/master/examples/peripherals/lcd/spi_lcd_touch/README.md)]
     */
    esp_lcd_panel_dev_config_t jd_cfg= {
        .reset_gpio_num = GPIO_NUM_NC,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_jd9853(panel_io_handle, &jd_cfg, &panel_handle));

    esp_lcd_panel_set_gap(panel_handle, 34, 0);

    /* 1.4 复位 + 初始化 + 开显示 */
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    esp_lcd_panel_invert_color(panel_handle, true);
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

    gpio_config_t bk_gpio = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << LCD_PIN_BL,
    };
    gpio_config(&bk_gpio);
    gpio_set_level(LCD_PIN_BL, 1);
    
   //Set_Backlight(80);      //0~100    
}
#endif
#if 0



void display_init(void)
{
    lcd_reset();
    Backlight_Init();
    esp_err_t ret = ESP_OK;

    /* LCD initialization */
    ESP_LOGD(TAG, "Initialize SPI bus");
    const spi_bus_config_t buscfg = {
        .sclk_io_num = LCD_PIN_SCLK,
        .mosi_io_num = LCD_PIN_MOSI,
        .miso_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = LCD_H_RES * 40 * 2,
        #if defined(CONFIG_EXAMPLE_DISPLAY_ROTATION_90_DEGREE) || defined(CONFIG_EXAMPLE_DISPLAY_ROTATION_270_DEGREE)
        .max_transfer_sz = EXAMPLE_LCD_V_RES * EXAMPLE_LCD_DRAW_BUFF_HEIGHT * sizeof(uint16_t),
        #endif
        
    };
    spi_bus_initialize(LCD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO);

    ESP_LOGD(TAG, "Install panel IO");
    const esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = LCD_PIN_DC,
        .cs_gpio_num = LCD_PIN_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    esp_lcd_new_panel_io_spi(LCD_SPI_HOST, &io_config, &panel_io_handle);
    ESP_LOGD(TAG, "Install LCD driver");
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = GPIO_NUM_NC,
        .rgb_endian = LCD_RGB_ENDIAN_BGR,
        .bits_per_pixel = 16,
        
    };

   
    panel_config.rgb_endian = LCD_RGB_ENDIAN_BGR;
    esp_lcd_new_panel_jd9853(panel_io_handle, &panel_config, &panel_handle);
    
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel_handle, 34, 0));

    esp_lcd_panel_reset(panel_handle);
    esp_lcd_panel_init(panel_handle);
    esp_lcd_panel_invert_color(panel_handle, true);
    esp_lcd_panel_disp_on_off(panel_handle, true);

    Set_Backlight(80);
    
    //test_draw_bitmap(lcd_panel);
}
#endif
