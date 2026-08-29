#include "delay.h"
#include "FreeRTOS.h"
#include "stm32f4xx.h"                  // Device header


//F407系列： 21Mhz最大的定时时间为798915us
void Delay_us(uint32_t nus)
{        
    uint32_t ticks;
    uint32_t told,tnow,tcnt=0; 
	ticks=nus*(SystemCoreClock/1000000);//微妙延时需要的节拍数 
	uint32_t reload=SysTick->LOAD;    	//系统定时器的重载值，记录系统定时需要计数的计数值   
	told=SysTick->VAL;            		//刚进入时的当前计数值	例:100
 
    /* 挂起调度器[可选,会导致高优先级任务无法抢占当前任务，但能够提高当前任务时间的精确性] */
    //vTaskSuspendAll();    
 
    while(1)
    {
        tnow=SysTick->VAL;		//读取一次当前计数值
        
        if(tnow!=told)
        {     
            /* SYSTICK是一个递减的计数器 */
            if(tnow<told)
                tcnt+=told-tnow;        
            else 
                tcnt+=reload-tnow+told;      
            
            told=tnow;
            
            /* 时间超过/等于要延迟的时间,则退出。*/
            if(tcnt>=ticks)
                break;            
        }  
    }

    /* 恢复调度器[可选] */
    //xTaskResumeAll();
}  



void Delay_ms(uint32_t  nms)
{	
	vTaskDelay(nms);
}














//8分频换1微秒  168/8=21MHz     21个数
//换1毫秒		21000个数
//volatile uint8_t tick_us=0; //2^8-1 1微秒的延时函数计数值
//volatile uint16_t tick_ms=0; //2^16-1 1毫秒的延时函数计数值

///*
//	系统延时函数的初始化
//	作用：	1.设置系统定时器的时钟频率
//			2.初始化延时函数(us,ms)计数值
//	参数：	传递系统的时钟频率
//			例如：	Delay_Init(168) -->指定系统频率168MHz
//					Delay_Init(72) -->指定系统频率72MHz
//*/

//void Delay_Init(uint8_t sysclk)
//{
//	//设置系统定时器使用AHB的8分频作为时钟源(频率低，计数范围大)F407--168/8=21MHz
//	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);
//	tick_us=sysclk/8;
//	tick_ms=tick_us*1000;
//}

////32F407   8分频最大计数2^24位/(168MHz/8)=16777215/21000000=0.798915s=798.915ms
//void Delay_us(uint32_t nus)   //延时微秒
//{
//	//使用意外处理方法，防止中断与进程使用的时候，有一方把系统定时器关闭了，导致阻塞
//	uint32_t temp=0;
//	
//	//此方法需要注意最大计数范围
//	SysTick->CTRL &= ~(0x01<<0);  //关闭定时器，保持静止环境，防止定时器记录旧值
//	SysTick->LOAD = tick_us*nus-1;		//计数值（多少微秒） 也就是1微秒所需的计数值*需要的微秒数-1
//	SysTick->VAL =  0;		//当前值寄存器，清零
//	SysTick->CTRL |= (0x01<<0); //启用系统定时器 
//	//while((SysTick->CTRL&0x01<<16)==0);
//	//SysTick->CTRL &= ~(0x01<<0); //延时完成，关闭定时器
//	do
//	{
//		temp = SysTick->CTRL;
//	}while(temp&(0x01<<0) && !(temp&(0x01<<16))); //新增的一层判断，如果定时器被关闭，或者标志位被置0，再关闭一次，保险
//	SysTick->CTRL &=~(1<<0);  //关闭系统定时器
//}

//void Delay_ms(uint32_t nms)   //延时毫秒
//{
//	uint32_t temp=0;
//	SysTick->CTRL &= ~(0x01<<0);  //关闭定时器，保持静止环境，防止定时器记录旧值
//	while(nms--)  //可以运行nms次，并且一次是1毫秒,此方法无视最大计数范围
//	{
//		SysTick->LOAD = tick_ms-1;		//计数值（多少毫秒） 也就是1微秒所需的计数值*需要的微秒数-1
//		SysTick->VAL =  0;		//当前值寄存器，清零
//		SysTick->CTRL |= (0x01<<0); //启用系统定时器 
////		while((SysTick->CTRL&0x01<<16)==0);
////		SysTick->CTRL &= ~(0x01<<0);
//		do
//		{
//			temp = SysTick->CTRL;
//		}while(temp&(0x01<<0) && !(temp&(0x01<<16))); //新增的一层判断，如果定时器被关闭，或者标志位被置0，再关闭一次，保险
//		SysTick->CTRL &=~(1<<0);  //关闭系统定时器
//		  
//	}

//	
//}

