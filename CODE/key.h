#ifndef __KEY_H__
#define __KEY_H__

#include "stm32f4xx.h"
#define KEY_C (1<<5)

void Key16_Init(void);
char get_key_board(void);
uint8_t Key_unlock();




#endif




