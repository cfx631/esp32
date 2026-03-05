#ifndef __TAC9555_DRIVER_H__
#define __TCA9555_DRIVER_H__

#include "bsp_board.h"

void tca9555_driver_init(void);
void Set_EXIO(uint32_t pin,uint8_t state);
uint8_t Read_EXIO(uint32_t pin);


#endif