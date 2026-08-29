#include "pwm.h"

//脉冲调制
//使用GPIO外设引脚对接高级功能的输出输入口就是复用


void Pwm_Init(void)
{
	
	//初始化需要操作的引脚
	//首先需要使能对应外设时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
	//1.使能定时器时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM14, ENABLE);
	
	GPIO_InitTypeDef GPIOF_InitStruct={0};
	TIM_TimeBaseInitTypeDef TIM14_TimeBaseInitStruct={0};
	TIM_OCInitTypeDef TIM14_OCInitStruct={0};
	
	//配置外设参数
	//定义一个外设参数结构体
	
	GPIOF_InitStruct.GPIO_Mode=GPIO_Mode_AF;  //复用模式
	GPIOF_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOF_InitStruct.GPIO_Pin=GPIO_Pin_9;  //目标引脚 PF9 对应定时器TIM14_CH1  
	GPIOF_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOF_InitStruct.GPIO_Speed=GPIO_Low_Speed;  //低速，降低功耗，因为这个灯不需要反应那么快
	GPIO_Init(GPIOF,&GPIOF_InitStruct);
	
	//将引脚连接到对应的高级功能（定时器的输出通道）上
	GPIO_PinAFConfig(GPIOF,GPIO_PinSource9,GPIO_AF_TIM14);
	
	//初始化定时器的初始值 168MHz
	//1.配置定时器基本参数  一般Led的脉冲频率100Hz    周期：倒数--0.01s也就是10ms 
	
	TIM14_TimeBaseInitStruct.TIM_ClockDivision=0;   //二次分频，没有
	TIM14_TimeBaseInitStruct.TIM_CounterMode=TIM_CounterMode_Up;   //定时模式：向上计数
	TIM14_TimeBaseInitStruct.TIM_Period=(10000);		//计数计数值:时间*频率 = 
	TIM14_TimeBaseInitStruct.TIM_Prescaler=8400-1;		//预分频：设置频率大小  PBA1预分频值不为1，而是/4，所以PAB1*2/8400=84MHz/8400=10000Hz,计数时间=计数大小/频率=1s
	TIM14_TimeBaseInitStruct.TIM_RepetitionCounter=0;  //这个只有1和8能用
	TIM_TimeBaseInit(TIM14, &TIM14_TimeBaseInitStruct);
	
	
	//填充通道配置结构体
	
	TIM14_OCInitStruct.TIM_OCMode=TIM_OCMode_PWM1	;		//比较模式PWM1/PWM2		ARR<CCR  
	TIM14_OCInitStruct.TIM_OutputState=TIM_OutputState_Enable	;	//输出状态，是否允许输出PWM信号
	TIM14_OCInitStruct.TIM_Pulse=0	;	//比较值
	TIM14_OCInitStruct.TIM_OCPolarity=TIM_OCPolarity_Low	;	//输出极性（有效极性-有效电平）
	TIM_OC1Init(TIM14,&TIM14_OCInitStruct);
	
	//使能定时器
	TIM_Cmd(TIM14,ENABLE);
	
	
}
