#ifndef __USART2_H__
#define __USART2_H__
#define RECVSIZE_2 512

#include "stm32f4xx.h"                  // Device 


void Usart2_Init(uint32_t baud);
void usart2_sendchar(uint8_t ch);
void usart2_sendstr(char *str);


extern volatile uint16_t USART2_RX_STA;
extern volatile uint8_t re_data_buf_2[RECVSIZE_2];  //接收数据数组
extern volatile uint8_t tx_data_buf_2[RECVSIZE_2];  //发送数据数组




#endif


