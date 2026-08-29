#include "stm32f4xx.h"                  // Device header
#include "usart2.h"

volatile uint8_t re_data_buf_2[RECVSIZE_2];  //接收数据数组
volatile uint8_t tx_data_buf_2[RECVSIZE_2];  //发送数据数组
volatile uint16_t buf_cnt_2;	//数组标志位
volatile uint8_t recv_flag_2;	//接收	状态标志

volatile uint16_t USART2_RX_STA;   //数据接收完成标志位


//参数：波特率
void Usart2_Init(uint32_t baud)
{	
	
	GPIO_InitTypeDef GPIOA_InitStruct={0};
	USART_InitTypeDef USART2_InitStruct={0};
	NVIC_InitTypeDef NVICA_InitStruct={0};	//PA
	
	//使能USB串口2时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);	
 
	//使能对应GPIO引脚端口时钟（看看谁连在引脚上）  TX:发送PA2  RX：接收PA3
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
    
	//将引脚复用串口功能
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_USART2);
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_USART2);
	
	//配置外设参数
	//定义一个外设参数结构体

	GPIOA_InitStruct.GPIO_Mode=GPIO_Mode_AF;  //复用模式
	GPIOA_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOA_InitStruct.GPIO_Pin=GPIO_Pin_2 | GPIO_Pin_3;  //目标引脚 2   3
	GPIOA_InitStruct.GPIO_PuPd=GPIO_PuPd_UP;  //电路上拉
	GPIOA_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;  
	GPIO_Init(GPIOA,&GPIOA_InitStruct);
	
	
	//配置串口参数：波特率，停止位，校验位，数据位，硬件控制流
	printf("正在配置串口2...\r\n");
	USART2_InitStruct.USART_BaudRate=baud;	//配置波特率
	USART2_InitStruct.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不需要选择控制流，因为一般使用单片机不会传多大的数据，不会出现内存不够的现象
	USART2_InitStruct.USART_Mode=USART_Mode_Tx | USART_Mode_Rx;  //发送模式或者接收模式设置
	USART2_InitStruct.USART_Parity=USART_Parity_No;  //校验模式，不选择奇偶校验，直接使用软件层的协议规范实现对应的CRC校验
	USART2_InitStruct.USART_StopBits=USART_StopBits_2;	//停止位，如果是9600pbs，则一个电平持续104us*1/0.5/1.5/2（异步通信）,其实就是控制1个数据电平持续时间
	USART2_InitStruct.USART_WordLength=USART_WordLength_8b;	//数据位：可容纳数据的大小，使用的是ASCII，0-127刚好2^8,8位剩下内存
	USART_Init(USART2,&USART2_InitStruct);
       
	//使能串口中断
	USART_ITConfig(USART2,USART_IT_RXNE,ENABLE);  //使能并配置接收模式，因为不知道对方什么时候发送数据，所以要给中断
	
	//配置中断通道以及优先级
	printf("配置中断...\r\n");
	NVICA_InitStruct.NVIC_IRQChannel=USART2_IRQn;   //选择对应中断请求通道
	NVICA_InitStruct.NVIC_IRQChannelCmd=ENABLE;//打开通道
	NVICA_InitStruct.NVIC_IRQChannelPreemptionPriority=1;
	NVICA_InitStruct.NVIC_IRQChannelSubPriority=0;
	NVIC_Init(&NVICA_InitStruct);
	
	
	//使能对应串口
	USART_Cmd(USART2,ENABLE);
	

}

//发送单个字符
void usart2_sendchar(uint8_t ch)
{
	
    // 正确逻辑：先等发送缓冲区空（TXE），再写入数据
    while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET){}
    USART_SendData(USART2, ch);
    // 可选：等待数据完全发送完成（TC），保证连续发送稳定
    while (USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET){}


}

//发送字符串:使用指针作为参，直接传入字符串
void usart2_sendstr(char *str)
{
	while(*str != '\0')
	{
		usart2_sendchar(*str);
		str++;
	}
}

	 
void USART2_IRQHandler(void)
{
	if(USART_GetITStatus(USART2,USART_IT_RXNE)==SET)
	{
		uint8_t ch=USART_ReceiveData(USART2);	//接收数据函数,1字节
		USART1->DR = ch;
		if((USART2_RX_STA&(1<<15))==0)  //本次数据未接收完成
		{
			if(USART2_RX_STA<RECVSIZE_2)  //判断边界防越界
			{
				//清空定时器
				TIM_SetCounter(TIM2,0);
				if(USART2_RX_STA==0)
				{					
					TIM_Cmd(TIM2, ENABLE);  //使能定时器72
				}
				//记录接收的值
				re_data_buf_2[USART2_RX_STA++]=ch;
			}
			else
			{
				//超出数组大小强制结束接收
				USART2_RX_STA|=1<<15;
			}
		}
		//清除接收标志
		USART_ClearITPendingBit(USART2,USART_IT_RXNE);
	}
}



