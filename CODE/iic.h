#ifndef __IIC_H__
#define __IIC_H__

#include "stm32f4xx.h"
#include "delay.h"
#include "stdio.h"

#define SDA_CLOCK RCC_AHB1Periph_GPIOB   //引脚时钟
#define SCL_CLOCK RCC_AHB1Periph_GPIOB

#define SDA_PORT GPIOB  //引脚端口
#define SCL_PORT GPIOB

#define SDA_Pin GPIO_Pin_9   //引脚编号
#define SCL_Pin GPIO_Pin_8

#define SDA_H() GPIO_SetBits(SDA_PORT,SDA_Pin)
#define SDA_L() GPIO_ResetBits(SDA_PORT,SDA_Pin)

#define SCL_H() GPIO_SetBits(SCL_PORT,SCL_Pin)
#define SCL_L() GPIO_ResetBits(SCL_PORT,SCL_Pin)

#define SDA_IN() GPIO_ReadInputDataBit(SDA_PORT,SDA_Pin)
	//GPIO_SetBits(GPIOF,GPIO_Pin_9 | GPIO_Pin_10);   //高电平
	//GPIO_ResetBits(GPIOF,GPIO_Pin_9 | GPIO_Pin_10); //低电平

void Sda_Mode(GPIOMode_TypeDef GPIO_Mode);
void Iic_Init(void);
extern void Atc24c02_Write_Byte(uint8_t word_addr,uint8_t d);
extern void Atc24c02_Read_Byte(uint8_t word_addr,char* h);



#endif




