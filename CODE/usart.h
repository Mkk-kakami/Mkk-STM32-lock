#ifndef __USART_H__
#define __USART_H__

#include "stm32f4xx.h"                  // Device 
#define RECVSIZE 512
#define EVENT_USART1 (1<<5)  //标识串口接收完成
extern void Usart_Init(uint32_t baud);
extern void usart_sendchar(uint8_t ch);
extern void usart_sendstr(char *str);


extern volatile uint8_t recv_data_buf[RECVSIZE];  //接收数据数组
extern volatile uint16_t buf_cnt;	//数组标志位
extern volatile uint8_t recv_flag;	//接收	状态标志

#endif 

