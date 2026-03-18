#ifndef __BUTTON_DRIVER_H__
#define __BUTTON_DRIVER_H__

typedef enum{
    BUTTON_KEY1,
    BUTTON_KEY2,
    BUTTON_KEY3,
    BUTTON_KEY4,
    BUTTON_MAX
}button_id_t;

typedef enum{
    BUTTON_EVENT_SHORT_PRESS,        //短按
    BUTTON_EVENT_LONG_PRESS,         //长按
    BUTTON_EVENT_PEREAT,             //双击
}button_event_t;

typedef void (*button_event_cb_t)(button_id_t id,button_event_t event,void *user_data);

void button_driver_init(void);

void button_register_callback(button_event_cb_t cb,void *user_data);

#endif
