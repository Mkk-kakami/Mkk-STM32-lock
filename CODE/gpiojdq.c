#include "gpiojdq.h"

#include "stm32f4xx.h"                  // Device head

//使用库函数控制继电器  PB15
void Jdq_Init(void)
{
	//
	//首先需要使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOB_InitStruct={0};
	
	GPIOB_InitStruct.GPIO_Mode=GPIO_Mode_OUT;  //输出模式
	GPIOB_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOB_InitStruct.GPIO_Pin=GPIO_Pin_15;  //目标引脚 9 10
	GPIOB_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOB_InitStruct.GPIO_Speed=GPIO_Low_Speed;  //低速，降低功耗，因为这个灯不需要反应那么快
	GPIO_Init(GPIOB,&GPIOB_InitStruct);
	
	//配置输出的电平状态
	//高电平
	GPIO_ResetBits(GPIOB,GPIO_Pin_15); //低电平
	
}

//控制两个按键PA0  S1
void Key_S1_Init(void)
{
	//首先使能时钟分别需要开启控制E与A的端口
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);   //PA0
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOA_InitStruct={0};
	
	//----PA
	GPIOA_InitStruct.GPIO_Mode=GPIO_Mode_IN;  //输入模式
	GPIOA_InitStruct.GPIO_Pin=GPIO_Pin_0;  //目标引脚 0
	GPIOA_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIO_Init(GPIOA,&GPIOA_InitStruct);
	
}

uint8_t Jdq_unlock()
{
	Jdq_Init();
	Key_S1_Init();
//	while(1)
//	{
//		if(PAin(0))   //按下
//		{
//			Delay_ms(12);
//			while(PAin(0));
//			PBout(15)=1;
//			Delay_ms(2000);
//			PBout(15)=0;
//		}
//	}
}