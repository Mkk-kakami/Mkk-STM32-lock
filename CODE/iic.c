#include "iic.h"
#include "stm32f4xx.h"                  // Device header

/*
I2C有两种开发方式：
	1：模拟IIC，通过任意2个IO引脚，输出高低电平模拟IIC时序图，实时通信
	优势：通信引脚没有固定IO，只要该IO引脚能输出/输出电平都可以实现，引脚灵活
	缺点：通信速率较硬件IIC   --慢
	
	2：硬件IIC，依赖STM32内部的IIC控制器生成时序，
	优点：由于时序时通过硬件生成的，所以速率相对快
	缺点：IIC信号由固定IO引脚输出，一旦IO引脚被占用，无法实现IIC通信，且控制代码编写较为复杂

*/

//首先选择引脚并且初始化
void Iic_Init(void)
{
	//控制PF9/PF10两个灯
	//首先需要使能时钟
	RCC_AHB1PeriphClockCmd(SDA_CLOCK| SCL_CLOCK, ENABLE);
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOF_InitStruct={0};
	
	GPIOF_InitStruct.GPIO_Mode=GPIO_Mode_OUT;  //输出模式
	GPIOF_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOF_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOF_InitStruct.GPIO_Speed=GPIO_High_Speed;  //低速，降低功耗，因为这个灯不需要反应那么快
	
	GPIOF_InitStruct.GPIO_Pin=SDA_Pin;  
	GPIO_Init(SDA_PORT,&GPIOF_InitStruct);
	
	GPIOF_InitStruct.GPIO_Pin=SCL_Pin;
	GPIO_Init(SCL_PORT,&GPIOF_InitStruct);
	
	
}

//设置引脚模式,接收发送都是由SDA线操作，所以只需要设置SDA的模式
void Sda_Mode(GPIOMode_TypeDef GPIO_Mode)
{
		//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOF_InitStruct={0};
	
	GPIOF_InitStruct.GPIO_Mode=GPIO_Mode;  //输出模式
	GPIOF_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOF_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOF_InitStruct.GPIO_Speed=GPIO_Low_Speed;  //低速，降低功耗，因为这个灯不需要反应那么快
	
	GPIOF_InitStruct.GPIO_Pin=SDA_Pin;  
	GPIO_Init(SDA_PORT,&GPIOF_InitStruct);
}

//发送开始信号
void Iic_Start()
{
	//设置引脚为输出模式,SDA&SCL拉高>4.7us
	Sda_Mode(GPIO_Mode_OUT);
	
	SDA_H();
	SCL_H();
	Delay_us(5);
	
	//SDA线拉低4us
	SDA_L();
	Delay_us(5);
	
	//持续拉低SCL保持数据发送准备
	SCL_L();
}
//发送停止信号
void Iic_Stop()
{
	//设置引脚为输出模式，SCL拉高，SDA拉低大于4us
	SCL_H();
	SDA_L();
	Delay_us(5);
	
	//SCL&SDA拉高>4.7us
	SDA_H();
	Delay_us(5);
}

//确定发送位的优先级：高位优先
void Iic_Send_Byte(uint8_t d)  //I2C一次发送无符号1字节的数据
{
	//设置输出模式
	Sda_Mode(GPIO_Mode_OUT);
	//保持时钟线拉低，可以修改数据
	SCL_L();
	for(int i=0;i<8;i++)
	{						//因数据从高到低位发送，所以需要逐个判断高低，来拉低拉高电平
		if(d&(1<<(7-i)))  //d是整个数据，对应的位置与上1就可以判断是1还是0，然后将数据电平进行对应的变化
		{
			SDA_H();
		}
		else
		{
			SDA_L();
		}
		Delay_us(5);
		SCL_H();   //时钟线拉高开始发送，无法更改数据，通知对端接收数据（主机发送数据）
		Delay_us(5);
		
		SCL_L(); //发送完成，进入等待，为下一个数据做准备
	}
	
}

//发送应答信号
void Iic_Send_Ack(uint8_t ack)  //I2C一次发送无符号1字节的数据
{
	//设置输出模式
	Sda_Mode(GPIO_Mode_OUT);
	//保持时钟线拉低，可以修改数据
	SCL_L();						//因数据从高到低位发送，所以需要逐个判断高低，来拉低拉高电平
		if(ack)  //d是整个数据，对应的位置与上1就可以判断是1还是0，然后将数据电平进行对应的变化
		{
			SDA_H();  //ack应答：高电平是无效应答信号
		}
		else
		{
			SDA_L();	//低电平是有效应答信号
		}
		Delay_us(5);
		SCL_H();   //时钟线拉高开始发送，无法更改数据，通知对端接收数据（主机发送数据）
		Delay_us(5);
		
		SCL_L(); //发送完成，进入等待，为下一个数据做准备
	}
	

//接收一字节的数据
uint8_t Iic_Recv_Byte(void)
{
	uint8_t ack=0;
	Sda_Mode(GPIO_Mode_IN);   //设置为输入模式接收数据
	
	SCL_L();  //拉低时钟线，让模块准备发送数据
	Delay_us(5);
	
	SCL_H();
	Delay_us(5);
	
	if(SDA_IN())
	{
		ack=1;
	}
	else
	{
		ack=0;
	}
	
	SCL_L();  //拉低时钟线，准备下一个数据
	Delay_us(5);
	
	return ack;
	
	
}
	
//AT24C02 的设备地址
#define ADDR_R 0xA1 //读操作的设备地址
#define ADDR_W 0xA0 //写操作的设备地址

void Atc24c02_Write_Byte(uint8_t word_addr,uint8_t d)
{
	
	uint8_t ack=0;
	//发送起始信号
	Iic_Start();
	//发送设备地址--写
	Iic_Send_Byte(ADDR_W);
	//接收AT24C02返回的应答信号
	ack=Iic_Recv_Byte();
	if(ack)
	{
		printf("ack 1 error\r\n");
		Iic_Stop();
		return;
		
	}
	
	//发送写入的目标内存地址
	Iic_Send_Byte(word_addr);
	ack=Iic_Recv_Byte(); //接收应答信号
	if(ack)
	{
		printf("ack 2 error\r\n");
		Iic_Stop();
		return;
	}
	
	//发送需要输出的数据
	Iic_Send_Byte(d);
	ack=Iic_Recv_Byte(); //接收应答信号
	if(ack)
	{
		printf("write data error\r\n");
		Iic_Stop();
		return;
	}
	
	
	Iic_Stop();
	printf("WRITE OK");
}

	
void Atc24c02_Read_Byte(uint8_t word_addr,char* h)
{
	uint8_t ack=0;
	//发送信号
	Iic_Start();
	
	//发送设备地址 --写权限，要发送需要读取的目的地址给AT
	Iic_Send_Byte(ADDR_W);
	ack=Iic_Recv_Byte();
	if(ack)
	{
		//高电平无效
		printf("read 1 error\r\n");
		Iic_Stop();
		return;
	}
	
	//发送存储空间地址--要查看的存储空间地址
	Iic_Send_Byte(word_addr);
	ack=Iic_Recv_Byte();
	if(ack)
	{
		//高电平无效
		printf("read 1 error\r\n");
		Iic_Stop();
		return;
	}
	
	//发送起始信号
	Iic_Start();
	
	//发送读取权限的设备地址--告知AT23C02发送主机数据
	Iic_Send_Byte(ADDR_R);
	ack=Iic_Recv_Byte();
	if(ack)
	{
		//高电平无效
		printf("read 1 error\r\n");
		Iic_Stop();
		return;	
	}
	
	//接收一个字节的数据
	*h=Iic_Recv_Byte();
	Iic_Send_Ack(1);//发送无效应答信号告知AT24C02停止发送数据
	
	//发送停止信号
	Iic_Stop();
	

		
		
}
	
	
	

