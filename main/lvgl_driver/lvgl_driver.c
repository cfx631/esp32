#include "lvgl_driver.h"
#include "lcd_driver.h"


void lvgl_driver_init()
{
    /*
     const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 3,         
        .task_stack = 8196,         
        .task_affinity = -1,        
        .task_max_sleep_ms = 1000,   
        .timer_period_ms = 10       
    };
    lvgl_port_init(&lvgl_cfg);
    */
    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    // 3. 注册显示
    static lv_disp_t *disp_handle;

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = panel_io_handle,      // 你的 SPI IO 句柄
        .panel_handle = panel_handle,      // 你的 JD9853 panel 句柄

        // 显存缓冲区大小：一帧 = LCD_H_RES * LCD_V_RES
        // 这里用 "一行 * 40 行" 的大小，内存占用适中
        .buffer_size = LCD_H_RES * 40,

        .double_buffer = true,             // 建议双缓冲，刷新更流畅
        .hres = LCD_H_RES,                 // 逻辑分辨率（你裁剪后的）
        .vres = LCD_V_RES,

        .monochrome = false,               // 彩屏
        
        .color_format = LV_COLOR_FORMAT_RGB565,  // 和底层 bits_per_pixel=16 对应

        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = true,              // 使用 DMA 传输
            .swap_bytes = true,           // 一般 RGB565 不需要字节交换
            .buff_spiram = true
        }
    };

    disp_handle = lvgl_port_add_disp(&disp_cfg);
    assert(disp_handle != NULL);
    ESP_LOGI("LVGL", "lvgl_driver_init done");
//添加输入设备

}