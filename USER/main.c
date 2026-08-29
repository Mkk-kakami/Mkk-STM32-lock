#include "stm32f4xx.h"                  // Device 
#include <FreeRTOS.h>
#include <task.h>
#include "gpio.h"
#include "timer2.h"
#include "delay.h"
#include "usart.h"
#include "stdio.h"
#include "string.h"
#include "flash.h"
#include "iic.h"
#include "stdint.h"
#include "bmp.h"
#include "oled.h"
#include "spi.h"
#include "key.h"
#include "as608.h"
#include "usart2.h"
#include "semphr.h"  //信号量
#include "event_groups.h"  //事件标志组
#include "gpiojdq.h"
#include "rc522.h"

//PLL_M
//HSE_VALUE
#define KEY_1 (1<<0)
#define AS608_2 (1<<1)
#define RFID_3 (1<<2)
#define DX_4 (1<<3)
//第五被串口1用了
//第六按键数组改变用了





struct __FILE { int handle; /* Add whatever you need here */ };
FILE __stdout;
FILE __stdin;


int fputc(int ch, FILE *f) {
//  if (DEMCR & TRCENA) {
//    while (ITM_Port32(0) == 0);
//    ITM_Port8(0) = ch;}
	//使用自己的方法
	usart_sendchar(ch);
	
  return(ch);
}


extern struct PASS flash_pass;
extern struct SysPara As608_pare;

//创建任务==========================================
static void Key_task(void *pvP);   //矩阵按键
static TaskHandle_t Key_handle = NULL;

static void As608_task(void *pvP);   //指纹模块
static TaskHandle_t As608_handle = NULL;

static void Rc522_task(void *pvP);   //RFID
static TaskHandle_t Rc522_handle = NULL;

static void JDQ_task(void *pvP);   //继电器
static TaskHandle_t JDQ_handle = NULL;

static void OLED_task(void *pvP);   //显示屏
static TaskHandle_t OLED_handle = NULL;

static void USART1_task(void *pvP);   //串口1
static TaskHandle_t USART1_handle = NULL;
//===================================================

//创建信号量（互斥）句柄==================================
SemaphoreHandle_t OLED_semaph=NULL;
SemaphoreHandle_t JDQ_semaph=NULL;
//===================================================

//创建事件标志组======================================
EventGroupHandle_t event_handle=NULL;
//===================================================

//创建消息队列=======================================

//==================================================

//PLL_M

int main()
{
	//产生周期性中断
	//SysTick_Config( SystemCoreClock / configTICK_RATE_HZ);	

	//将外部中断险优先级进行分组
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); 
	
	Usart_Init(115200);
			//获取任务标志组句柄
		event_handle = xEventGroupCreate();   //本质，多个bit标志位的组合，提供了24个bit表示事件发生
		if(event_handle == NULL)
		{
			printf("事件标志组创建失败\r\n");
		}
		else
		{
			printf("事件标志组创建成功\r\n");
		}
	Key16_Init();
	printf("键盘初始化\r\n");
	
	//密码数组
	Pwd_Init();    //检测密码初始化
	printf("密码初始化\r\n");
	
	//继电器初始化
	Jdq_Init();
	printf("继电器初始化\r\n");
		
	//创建任务
	xTaskCreate(Key_task,
				"Key_task",
				512,
				NULL,
				5,
				&Key_handle
				);
//	
//	xTaskCreate(As608_task,
//				"As608_task",
//				512,
//				NULL,
//				6,
//				&As608_handle
//				);
//				
//	xTaskCreate(Rc522_task,
//				"Rc522_task",
//				512,
//				NULL,
//				7,
//				&Rc522_handle
//				);
				
	xTaskCreate(JDQ_task,
				"JDQ_task",
				512,
				NULL,
				1,
				&JDQ_handle
				);
				
	xTaskCreate(OLED_task,
				"OLED_task",
				512,
				NULL,
				2,
				&OLED_handle
				);

	xTaskCreate(USART1_task,
				"USART1_task",
				512,
				NULL,
				4,
				&USART1_handle
				);
	

        /* 开启任务调度 --  立刻开启SysTick产生周期性中断，用于判断任务的状态*/
		printf("任务调度\r\n");
        vTaskStartScheduler(); 
		
}



static void Key_task(void *pvP)   //矩阵按键返回1
{
	for(;;)
	{
		uint8_t unlock=0;
		unlock=Key_unlock();
		if(unlock==1)xEventGroupSetBits(event_handle,KEY_1),unlock=0;
		vTaskDelay(100);
	}
}

static void As608_task(void *pvP)   //指纹模块返回2
{
	Usart2_Init(57600);
	printf("开始初始化定时器\r\n");
	Timer2_Init(1000-1,8400-1);  //10ms中断
	printf("定时器初始化完成\r\n");
	USART2_RX_STA=0;		//清零
	TIM_Cmd(TIM2, DISABLE); //关闭定时器2
	printf("关闭定时器2\r\n");
	printf("串口2初始化完成...\r\n");
	printf("运行中......\r\n");
	GPIOB_Init();

	for(;;)
	{
		uint8_t unlock=0;
		while(AS_HandShake(&AS608_Addr))
		{
			printf("连接模块中。。。\r\n");
			
		}
			printf("握手成功\r\n");
		
		printf("开始读取系统数据：......\r\n");
		AS_ReadSysPara(&As608_pare);
		unlock=As608_unlock();
		if(unlock==2)xEventGroupSetBits(event_handle,AS608_2);    //判断到指纹解锁，置位事件标志位
		vTaskDelay(100);
	}
}

static void Rc522_task(void *pvP)   //RFID返回3
{
	for(;;)
	{
		uint8_t unlock=0;
		unlock=Rc522_unlock();
		if(unlock==3)xEventGroupSetBits(event_handle,RFID_3);
		vTaskDelay(500);
	}
}

static void JDQ_task(void *pvP)   //继电器
{
	
	for(;;)
	{
		printf("继电器执行\r\n");
		//用于保存事件标志组中的所有事件值
		EventBits_t bit;
		//等待事件1或2发生
			bit=xEventGroupWaitBits    //等待标志位
			(
				event_handle,       //等待哪个标志组
				KEY_1 | AS608_2 | RFID_3 ,			//等待组内哪个位置1
				pdTRUE,		//获取到之后是否清空该位
				pdFALSE,	//pdFALSE或/pdTURE与唤醒（只要有一个目标位置位就唤醒还是要全部）
				portMAX_DELAY		//等待时间
			);
		printf("事件标志组中的值：%x\r\n",bit);
		if(bit&KEY_1)
		{
			//1<0
			PBout(15)=1;

		}
		else if(bit&AS608_2)
		{
			PBout(15)=1;

		}
		else if(bit&RFID_3)
		{
			PBout(15)=1;

		}
			vTaskDelay(3000);
			PBout(15)=0;
			
	}
}

static void OLED_task(void *pvP)   //OLED显示屏
{
	for(;;)
	{
		Oled_show();
		vTaskDelay(100);
	}
}

static void USART1_task(void *pvP)   //USART1串口1
{
	for(;;)
	{
		//用于保存事件标志组中的所有事件值
		EventBits_t bit;
		//等待事件1或2发生
			bit=xEventGroupWaitBits    //等待标志位
			(
				event_handle,       //等待哪个标志组
				KEY_1 | AS608_2 | RFID_3 ,			//等待组内哪个位置1
				pdTRUE,		//获取到之后是否清空该位
				pdFALSE,	//pdFALSE或/pdTURE与唤醒（只要有一个目标位置位就唤醒还是要全部）
				portMAX_DELAY		//等待时间
			);
		printf("事件标志组中的值：%x\r\n",bit);
		if(bit&KEY_1)
		{
			//1<0
			printf("1.矩阵按键解锁\r\n");
		}
		else if(bit&AS608_2)
		{
			printf("2.AS608解锁\r\n");
		}
		else if(bit&RFID_3)
		{
			printf("3.RFID解锁\r\n");
		}
		vTaskDelay(100);
	}
}





//==============================钩子函数======================================================================================
void vApplicationTickHook( void )
{

}


void vApplicationMallocFailedHook( void )
{

	taskDISABLE_INTERRUPTS();
	for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationIdleHook( void )
{

}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
	( void ) pcTaskName;
	( void ) pxTask;

	taskDISABLE_INTERRUPTS();
	for( ;; );
}

