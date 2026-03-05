#ifndef __LCD_DRIVER_H__
#define __LCD_DRIVER_H__


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/i2c_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_dev.h"
#include "esp_lcd_jd9853.h"

#define LCD_PIN_MOSI   GPIO_NUM_9
#define LCD_PIN_SCLK   GPIO_NUM_4
#define LCD_PIN_CS     GPIO_NUM_3
#define LCD_PIN_DC     GPIO_NUM_7

/* 根据你的屏幕分辨率修改 */
#define LCD_H_RES      172
#define LCD_V_RES      320


extern esp_lcd_panel_handle_t panel_handle;     //面板本身的抽象，面向的是画图/控制显示的操作，而不是底层总线

extern esp_lcd_panel_io_handle_t panel_io_handle;   //IO层句柄，代表面板IO接口，也就是桌面通过总线把数据/命令发送出去

void display_init(void);

#endif
