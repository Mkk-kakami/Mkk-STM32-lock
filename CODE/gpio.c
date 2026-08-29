#include "gpio.h"

#include "stm32f4xx.h"                  // Device head

//使用库函数控制两个灯
void Led_Init(void)
{
	//控制PF9/PF10两个灯
	//首先需要使能时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOF_InitStruct={0};
	
	GPIOF_InitStruct.GPIO_Mode=GPIO_Mode_OUT;  //输出模式
	GPIOF_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOF_InitStruct.GPIO_Pin=GPIO_Pin_9 | GPIO_Pin_10;  //目标引脚 9 10
	GPIOF_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOF_InitStruct.GPIO_Speed=GPIO_Low_Speed;  //低速，降低功耗，因为这个灯不需要反应那么快
	GPIO_Init(GPIOF,&GPIOF_InitStruct);
	
	//配置输出的电平状态
	//GPIO_SetBits(GPIOF,GPIO_Pin_9 | GPIO_Pin_10);   //高电平
	GPIO_ResetBits(GPIOF,GPIO_Pin_9 | GPIO_Pin_10); //低电平
	
}

//控制两个按键PA0 | PE2
void Key_Init(void)
{
	//首先使能时钟分别需要开启控制E与A的端口
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);   //PA0
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);   //PE2
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOA_InitStruct={0};
	GPIO_InitTypeDef GPIOE_InitStruct={0};
	
	//----PA
	GPIOA_InitStruct.GPIO_Mode=GPIO_Mode_IN;  //输入模式
	GPIOA_InitStruct.GPIO_Pin=GPIO_Pin_0;  //目标引脚 0
	GPIOA_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIO_Init(GPIOA,&GPIOA_InitStruct);
	
	//----PE
	GPIOE_InitStruct.GPIO_Mode=GPIO_Mode_IN;  //输入模式
	GPIOE_InitStruct.GPIO_Pin=GPIO_Pin_2;  //目标引脚 2
	GPIOE_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIO_Init(GPIOE,&GPIOE_InitStruct);
	
}

//中断控制器
void EXTI0_Init(void)    //控制按钮PA0以及PE2的中断
{
	//时钟使能
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	//配置外部中断线
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA,EXTI_PinSource0);  //PA0
	SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE,EXTI_PinSource2);  //PE2
	
	//配置外部中断模式,定义外部信息结构体变量
	EXTI_InitTypeDef EXTIA_InitStruct={0};
	EXTI_InitTypeDef EXTIE_InitStruct={0};
	//----PA0
	EXTIA_InitStruct.EXTI_Line=EXTI_Line0;	//选择外部中断线
	EXTIA_InitStruct.EXTI_LineCmd=ENABLE;	//使能外部事件/中断控制器
	EXTIA_InitStruct.EXTI_Mode=EXTI_Mode_Interrupt;	//选择外部事件/中断控制器的运行模式：中断模式
	EXTIA_InitStruct.EXTI_Trigger=EXTI_Trigger_Falling;	//选择检测输入的信号是上下沿还是双边沿:此处为下降沿
	EXTI_Init(&EXTIA_InitStruct);
	//----PE2
	EXTIE_InitStruct.EXTI_Line=EXTI_Line2;	//选择外部中断线
	EXTIE_InitStruct.EXTI_LineCmd=ENABLE;	//使能外部事件/中断控制器
	EXTIE_InitStruct.EXTI_Mode=EXTI_Mode_Interrupt;	//选择外部事件/中断控制器的运行模式：中断模式
	EXTIE_InitStruct.EXTI_Trigger=EXTI_Trigger_Rising;	//选择检测输入的信号是上下沿还是双边沿:此处为上升沿
	EXTI_Init(&EXTIE_InitStruct);
	
	//配置嵌套向量中断控制器，定义对应数据结构体进行填充
	NVIC_InitTypeDef NVICA_InitStruct={0};  //PA
	NVIC_InitTypeDef NVICE_InitStruct={0};	//PE
	//----PA0
	NVICA_InitStruct.NVIC_IRQChannel=EXTI0_IRQn;   //选择对应中断请求通道
	NVICA_InitStruct.NVIC_IRQChannelCmd=ENABLE;//打开通道
	NVICA_InitStruct.NVIC_IRQChannelPreemptionPriority=3;
	NVICA_InitStruct.NVIC_IRQChannelSubPriority=0;
	NVIC_Init(&NVICA_InitStruct);
	//----PE2
	NVICE_InitStruct.NVIC_IRQChannel=EXTI2_IRQn;   //选择对应中断请求通道
	NVICE_InitStruct.NVIC_IRQChannelCmd=ENABLE;//打开通道
	NVICE_InitStruct.NVIC_IRQChannelPreemptionPriority=2;
	NVICE_InitStruct.NVIC_IRQChannelSubPriority=0;
	NVIC_Init(&NVICE_InitStruct);
	
}


