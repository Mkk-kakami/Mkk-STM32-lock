#include "timer.h"
#include "stm32f4xx.h"                  // Device 

//void Timer2_Init(void)
//{
//	//使能时钟
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
//	
//	//配置定时器基本参数
//	TIM_TimeBaseInitTypeDef TIM2_TimeBaseInitStruct={0};
//	TIM2_TimeBaseInitStruct.TIM_ClockDivision=0;   //二次分频，没有
//	TIM2_TimeBaseInitStruct.TIM_CounterMode=TIM_CounterMode_Up;   //定时模式：向上计数
//	TIM2_TimeBaseInitStruct.TIM_Period=2000;		//需要计数的大小
//	TIM2_TimeBaseInitStruct.TIM_Prescaler=8400-1;		//预分频：频率大小  PBA1预分频值不为1，而是/4，所以PAB1*2/8400=84MHz/8400=10000Hz,计数时间=计数大小/频率=1s
//	TIM2_TimeBaseInitStruct.TIM_RepetitionCounter=0;  //这个只有1和8能用
//	TIM_TimeBaseInit(TIM2, &TIM2_TimeBaseInitStruct);
//	
//	//配置内部中断NVIC（嵌套向量中断控制器）
//	//1.配置分组，在main函数里
//	//2.选择中断请求通道并且打开以及配置优先级
//	NVIC_InitTypeDef NVIC2_InitStruct={0};
//	NVIC2_InitStruct.NVIC_IRQChannel=TIM2_IRQn;	//指定中断请求通道
//	NVIC2_InitStruct.NVIC_IRQChannelCmd=ENABLE;	//使能
//	NVIC2_InitStruct.NVIC_IRQChannelPreemptionPriority=0;
//	NVIC2_InitStruct.NVIC_IRQChannelSubPriority=0;
//	NVIC_Init(&NVIC2_InitStruct);
//	
//	//使能对应的中断
//	TIM_ITConfig(TIM2, TIM_IT_Update,ENABLE);
//	
//	//打开定时器
//	TIM_Cmd(TIM2,ENABLE);
//	
//}

////写中断服务函数
//void TIM2_IRQHandler(void)
//{
//	//判断是否触发中断
//	if(TIM_GetITStatus(TIM2,TIM_IT_Update)==SET)
//	{
//		//操作
//		GPIO_ToggleBits(GPIOF,GPIO_Pin_9);
//		
//		//清除
//		TIM_ClearITPendingBit(TIM2,TIM_IT_Update);
//	}
//}

