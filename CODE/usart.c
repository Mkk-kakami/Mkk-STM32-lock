#include "stm32f4xx.h"                  // Device header
#include "usart.h"
#include "FreeRTOS.h"
#include "event_groups.h" 

volatile uint8_t recv_data_buf[RECVSIZE] = {0};  //接收数据数组
volatile uint16_t buf_cnt=0;	//数组标志位
volatile uint8_t recv_flag=0;	//接收	状态标志

extern EventGroupHandle_t event_handle;
//参数：波特率
void Usart_Init(uint32_t baud)
{	
	GPIO_InitTypeDef GPIOA_InitStruct={0};
	USART_InitTypeDef USART1_InitStruct={0};
	NVIC_InitTypeDef NVICA_InitStruct={0};	//PA
	
	//使能USB串口1时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
 
	//使能对应GPIO引脚（看看谁连在引脚上）  TX:发送PA9   RX：接收PA10
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
    
	//将引脚连接到串口功能
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);
	
	//配置引脚参数
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	
	//配置外设参数
	//定义一个外设参数结构体

	GPIOA_InitStruct.GPIO_Mode=GPIO_Mode_AF;  //复用模式
	GPIOA_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOA_InitStruct.GPIO_Pin=GPIO_Pin_9 | GPIO_Pin_10;  //目标引脚 9 10
	GPIOA_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOA_InitStruct.GPIO_Speed=GPIO_Low_Speed;  
	GPIO_Init(GPIOA,&GPIOA_InitStruct);
	
	//配置串口参数：波特率，停止位，校验位，数据位，硬件控制流
	
	USART1_InitStruct.USART_BaudRate=baud;	//配置波特率
	USART1_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不需要选择控制流，因为一般使用单片机不会传多大的数据，不会出现内存不够的现象
	USART1_InitStruct.USART_Mode=USART_Mode_Tx | USART_Mode_Rx;  //发送模式或者接收模式设置
	USART1_InitStruct.USART_Parity=USART_Parity_No;  //校验模式，不选择奇偶校验，直接使用软件层的协议规范实现对应的CRC校验
	USART1_InitStruct.USART_StopBits=USART_StopBits_1;	//停止位，如果是9600pbs，则一个电平持续104us*1/0.5/1.5/2（异步通信）,其实就是控制1个数据电平持续时间
	USART1_InitStruct.USART_WordLength=USART_WordLength_8b;	//数据位：可容纳数据的大小，使用的是ASCII，0-127刚好2^8,8位剩下内存
	USART_Init(USART1,&USART1_InitStruct);
       
	//使能串口中断
	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);  //使能并配置接收模式，因为不知道对方什么时候发送数据，所以要给中断
	
	//配置中断通道以及优先级
	
	NVICA_InitStruct.NVIC_IRQChannel=USART1_IRQn;   //选择对应中断请求通道
	NVICA_InitStruct.NVIC_IRQChannelCmd=ENABLE;//打开通道
	NVICA_InitStruct.NVIC_IRQChannelPreemptionPriority=6;
	NVICA_InitStruct.NVIC_IRQChannelSubPriority=0;
	NVIC_Init(&NVICA_InitStruct);
	
	//使能对应串口
	USART_Cmd(USART1,ENABLE);
	
  
}

//发送单个字符
void usart_sendchar(uint8_t ch)
{
    // 第一步：等待发送数据寄存器为空（TXE），才能写入新字符
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    // 第二步：写入要发送的字符
    USART_SendData(USART1, ch);
    // 第三步：可选：等待传输完成（确保字符发出去）
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}

//发送字符串:使用指针作为参，直接传入字符串
void usart_sendstr(char *str)
{
	while(*str != '\0')
	{
		usart_sendchar(*str);
		str++;
	}
}

void USART1_IRQHandler(void)
{
	BaseType_t pxHigherPriorityTaskWoken=pdFALSE;   //判断中断唤醒的任务优先级是否比当前运行的任务优先级高，中断接收后是否进行切换任务，不能中断里调用任务，会卡死崩溃，所以要标记
	if(USART_GetITStatus(USART1,USART_IT_RXNE)==SET)
	{
		uint8_t ch=USART_ReceiveData(USART1);	//接收数据函数
		
		//接收到之后再发给对面
		//usart_sendchar(ch);    //里面有循环，会耗时，导致接收之后没有及时退出，接收不完整
		
		//使用库函数的发送   ,但是在中断里面发送还是会耗时，放到主循环操作，中断只接收
		//USART_SendData(USART1,ch);
		
		recv_data_buf[buf_cnt++]=ch;
		
		if(ch=='#'|| buf_cnt == 512)  //因为传输遇到‘/0’就不会发送了，所以需要自己添加一个尾标志
		{
			xEventGroupSetBitsFromISR(event_handle,EVENT_USART1,&pxHigherPriorityTaskWoken);
			//recv_flag=1;  //接收结束
			buf_cnt=0;
		}
		
		//清除接收标志
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	}
	if(pxHigherPriorityTaskWoken)   //为真，唤醒的任务优先级大于被中断的
	{								//因为FreeRTOS不会帮忙直接执行
									//并且中断优先级必须在FreeRTOS的控制范围
		portYIELD_FROM_ISR(pxHigherPriorityTaskWoken);  //切换上下文,直接执行被唤醒的任务
	}
}