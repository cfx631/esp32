#include "button_driver.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include "tca9555_driver.h"
#include "esp_io_expander_tca95xx_16bit.h"


static const char *TAG="button";

#define KEY4_GPIO_NUM GPIO_NUM_0
#define KEY1_EXIO_PIN IO_EXPANDER_PIN_NUM_9
#define KEY2_EXIO_PIN IO_EXPANDER_PIN_NUM_10
#define KEY3_EXIO_PIN IO_EXPANDER_PIN_NUM_11

#define DEBOUNCE_TICKS   2
#define LONG_PRESS_TICKS 50
#define REPEAT_TICKS 10

typedef enum 
{
    /* data */
    BTN_IDIE,     //空闲状态
    BTN_DEBOUNCE,   //消抖状态
    BTN_PRESS,      //按下状态
    BTN_LONG_PRESSED,     //长按状态
}button_state_t;

typedef struct
{
    /* data */
    button_state_t state;      //当前的状态
    uint32_t tick;             //计数器
    uint32_t repeat_tick;
}btn_ctx_t;

static btn_ctx_t s_btn[BUTTON_MAX];

static button_event_cb_t s_bt_cb=NULL;
static void *s_bt_cb_data=NULL;


void button_register_callback(button_event_cb_t cb,void *user_data)
{
    s_bt_cb=cb;
    s_bt_cb_data=user_data;
}

static uint8_t read_raw(button_id_t id)
{
    uint8_t result = 0;
    switch (id)
    {
    case BUTTON_KEY1:
        result = Read_EXIO(KEY1_EXIO_PIN);  // 直接返回，不反转
        break;
    case BUTTON_KEY2:
        result = Read_EXIO(KEY2_EXIO_PIN);
        break;
    case BUTTON_KEY3:
        result = Read_EXIO(KEY3_EXIO_PIN);
        break;
    case BUTTON_KEY4:
        result = gpio_get_level(KEY4_GPIO_NUM) == 0 ? 1 : 0;  // GPIO0保持原逻辑
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

static void process_key(button_id_t id)
{
    btn_ctx_t *c=&s_btn[id];
    uint8_t pressed=read_raw(id);

    switch (c->state)
    {
    case BTN_IDIE:
        /* code */
        if(pressed)
        {
            c->state=BTN_DEBOUNCE;
            c->tick=0;
        }
        break;
    case BTN_DEBOUNCE:
        if(pressed)
        {
            if(++c->tick >= DEBOUNCE_TICKS)
            {
                c->state=BTN_PRESS;
                c->tick=0;
                c->repeat_tick=0;
            }
        }else{
            c->state=BTN_IDIE;
        }
        /* code */
        break;
    case BTN_PRESS:
        /* code */
        if(!pressed)
        {
            c->state=BTN_IDIE;
            if(s_bt_cb) s_bt_cb(id,BUTTON_EVENT_SHORT_PRESS,s_bt_cb_data);
        }else if(++c->tick >= LONG_PRESS_TICKS)
        {
            c->state=BTN_LONG_PRESSED;
            c->repeat_tick=0;
            if(s_bt_cb) s_bt_cb(id,BUTTON_EVENT_LONG_PRESS,s_bt_cb_data);
        }
        break;
    case BTN_LONG_PRESSED:
        if(!pressed)
        {
            c->state=BTN_IDIE;
        }else if(++c->repeat_tick >= REPEAT_TICKS)
        {
            c->repeat_tick=0;
            if(s_bt_cb) s_bt_cb(id,BUTTON_EVENT_PEREAT,s_bt_cb_data);
        }
        /* code */
        break;
    default:
        break;
    }
}

void button_poll_task(void *arg)
{
    while(1)
    {
        for(int i=0;i<BUTTON_MAX;i++)
        {
            process_key(i);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void button_driver_init(void)
{
    gpio_config_t io_config={
        .intr_type=GPIO_INTR_DISABLE,
        .mode=GPIO_MODE_INPUT,
        .pin_bit_mask=(1ULL << KEY4_GPIO_NUM),
        .pull_down_en=GPIO_PULLDOWN_DISABLE,
        .pull_up_en=GPIO_PULLUP_ENABLE,
    };
    gpio_config(&io_config);

    xTaskCreate(button_poll_task,"button_poll_task",4096,NULL,5,NULL);
    
    ESP_LOGI(TAG,"button task already create");
}