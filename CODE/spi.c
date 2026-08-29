#include "spi.h"
#include "delay.h"
#include "sys.h"

void Spi_Gpio_Init()
{
	//首先需要使能时钟
	RCC_AHB1PeriphClockCmd(SCLK_CLOCK | MISO_CLOCK | MOSI_CLOCK | CS_CLOCK, ENABLE);
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIOB_InitStruct={0};
	
	GPIOB_InitStruct.GPIO_Mode=GPIO_Mode_OUT;  //输出模式
	GPIOB_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIOB_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
	GPIOB_InitStruct.GPIO_Speed=GPIO_High_Speed;  //高速
	
	GPIOB_InitStruct.GPIO_Pin=SCLK_Pin ;  //SCLK
	GPIO_Init(SCLK_PORT,&GPIOB_InitStruct);

	GPIOB_InitStruct.GPIO_Pin=MOSI_Pin ;  //MOSI
	GPIO_Init(MOSI_PORT,&GPIOB_InitStruct);
	
	GPIOB_InitStruct.GPIO_Pin=CS_Pin ;  //CS
	GPIO_Init(CS_PORT,&GPIOB_InitStruct);
	
	//主进需要设置输入模式
	GPIOB_InitStruct.GPIO_Mode=GPIO_Mode_IN;  //输入模式
	GPIOB_InitStruct.GPIO_Pin=MISO_Pin ;  //MISO
	GPIO_Init(MISO_PORT,&GPIOB_InitStruct);
	
	//刚初始化结束，需要设置空闲模式
	//模式0，时钟线在空闲状态是低电平
	CS_OUT()=1;		//CS处于高电平是无效，空闲
	SCLK_OUT()=0;   //时钟
	
}

//SPI的操作函数（包含接收数据以及发送）
uint8_t spi_sendbyte(uint8_t byte)
{
	int i=0;
	uint8_t d=0;
	SCLK_OUT() =0;
	for(i=0;i<8;i++)
	{
		//模块接收数据，当第二边沿产生后立刻采集
		//硬件：MOSI线路如果比时钟线要长的更多，MOSI会比SCLK晚到，第二边沿产生瞬间模块就开始采集，此时只能采集到上一个bit的数据
		//为了避免这个问题发生，需要提前准备数据
		
		if(byte & (1<<(7-i)))   //判断数据电平高低并输出
			MOSI_OUT()=1; //
		else
			MOSI_OUT()=0;
		
		SCLK_OUT()=1;    //第一次边沿，数据准备完毕开始接收数据
		Delay_us(2);
		
		if(MISO_IN())			//采样MISO输入电平，接收数据
		{
			d |= (1<<(7-i));
		}
		
		SCLK_OUT()=0;		//输出低电平
		Delay_us(2);
		
		
	}
	return d;
}

uint16_t w25q128_readID()
{
	uint8_t m_id=0,d_id=0;
	
	//片选引脚拉低--选中W25Q128通信
	CS_OUT()=0;
	
	//发送读取设备ID的指令
	spi_sendbyte(0x90);
	
	//发送24bit地址0x000000,因为一次只能发1字节，所以分三次
	spi_sendbyte(0x00); 
	spi_sendbyte(0x00);
	spi_sendbyte(0x00);
	
	//由于W25Q128的读ID的时序图钟，没有标注发送什么数据，所以发送任意数据就可
	m_id=spi_sendbyte(0xFF);  //厂商ID
	d_id=spi_sendbyte(0xFF);	//设备ID
	
	//片选引脚拉高，释放W25Q128，停止通信
	CS_OUT()=1;
	
	return ((m_id<<8)|d_id);
	
}


void w25q128_writeEnable()
{
	//片选引脚拉低--选中通信
	CS_OUT()=0;
	
	//发送读使能的指令
	spi_sendbyte(0x06);
	
	
	//片选拉高-停止通信
	CS_OUT()=1;
	
}


uint16_t w25q128_writeDisable()
{
	//片选引脚拉低--选中通信
	CS_OUT()=0;
	
	//发送读失能的指令
	spi_sendbyte(0x04);
	
	
	//片选拉高-停止通信
	CS_OUT()=1;
	
}

//读取状态寄存器1
uint8_t w25q128_readStatus()
{
	uint8_t sta=0;
	
		//片选引脚拉低--选中通信
	CS_OUT()=0;
	
	//发送读取状态寄存器的指令
	spi_sendbyte(0x05);
	

	
	sta=spi_sendbyte(0xFF);		//接收状态寄存器发送的状态，并且为了不让函数是空参数，可以随便发送数据过去
	
		
	//片选拉高-停止通信
	CS_OUT()=1;
	
	return sta;			//读取一次就返回数据一次
}

//擦除扇区函数
void w25q128_sectorErase(uint32_t addr)
{
	uint8_t sta=0;
	
	//写使能
	w25q128_writeEnable();
	
	//注意，使能不要放到选片之后，因为使能本身已经有操作片选拉动电平，会导致提前拉高片选电平导致暂停通信
	//片选引脚拉低--选中通信
	CS_OUT()=0;
	
	//发送扇区擦除指令
	spi_sendbyte(0x20);
	
	//发送24bit地址0x000000,因为一次只能发1字节，所以分三次
	//需要从高位发送
	spi_sendbyte((addr>>16)&0xFF);   //0x123456>>8=0x12 &0xFF=0x12
	spi_sendbyte((addr>>8)&0xFF);				//0x123456>>8=0x1234&0xFF=0x34
	spi_sendbyte(addr&0xFF);		//0x123456&0xFF=0x56
	
	//片选拉高-停止通信
	CS_OUT()=1;
	
	//等待擦除完毕，读取状态寄存器的busy位读取状态知道是否擦除完毕
	while(1)
	{
		//读取一次状态寄存器的值,读取到0的时候就结束了
		
		sta=w25q128_readStatus();
		if((sta&0x01)==0)		//读取完毕退出循环，并且清零写使能，就是执行写失能
			break;
	}
	//写失能
	w25q128_writeDisable();
	
}

//擦除芯片函数
void w25q128_chipErase(uint32_t addr)
{
	uint8_t sta=0;
	
	//写使能
	w25q128_writeEnable();
	
	//注意，使能不要放到选片之后，因为使能本身已经有操作片选拉动电平，会导致提前拉高片选电平导致暂停通信
	//片选引脚拉低--选中通信
	CS_OUT()=0;
	
	//发送扇区擦除指令，不需要写设备地址，因为是擦除整个芯片的
	spi_sendbyte(0x60);
	

	//片选拉高-停止通信
	CS_OUT()=1;
	
	//等待擦除完毕，读取状态寄存器的busy位读取状态知道是否擦除完毕
	while(1)
	{
		//读取一次状态寄存器的值,读取到0的时候就结束了
		
		sta=w25q128_readStatus();
		if((sta&0x01)==0)		//读取完毕退出循环，并且清零写使能，就是执行写失能
			break;
	}
	//写失能
	w25q128_writeDisable();
	
}

//页编程（写入）最大256字节，超出就需要重新启动一次这个函数，内部会帮忙自动换页（切换区域）
void w25q128_writeData(uint32_t addr,uint8_t *pbuf,uint32_t len)
{
	uint8_t sta=0;
	
	//写使能
	w25q128_writeEnable();
	//片选拉低选中通信
	CS_OUT()=0;
	//发送页编程指令
	spi_sendbyte(0x02);
	
	//发送24位设备地址，需要从高位发送
	spi_sendbyte((addr>>16)&0xFF);   //0x123456>>8=0x12 &0xFF=0x12
	spi_sendbyte((addr>>8)&0xFF);				//0x123456>>8=0x1234&0xFF=0x34
	spi_sendbyte(addr&0xFF);		//0x123456&0xFF=0x56
	
	
	//发送需要写入的数据
	while(len--)
	{
		spi_sendbyte(*pbuf++);  //先将当前的数据给函数使用然后将地址自增到下一位
	}
	//片选拉高停止通信
	CS_OUT()=1;
	
	//等待输入完毕，检查标志
	while(1)
	{
		//读取一次状态寄存器的值,读取到0的时候就结束了
		
		sta=w25q128_readStatus();
		if((sta&0x01)==0)		//读取完毕退出循环，并且清零写使能，就是执行写失能
			break;
	}
	//写失能
	w25q128_writeDisable();
	
	
}

//读数据
void w25q128_readData(uint32_t addr,uint8_t *pbuf,uint32_t len)
{
	
	//片选拉低选中通信
	CS_OUT()=0;
	//发送页编程指令
	spi_sendbyte(0x03);
	
	//发送24位设备地址，需要从高位发送
	spi_sendbyte((addr>>16)&0xFF);   //0x123456>>8=0x12 &0xFF=0x12
	spi_sendbyte((addr>>8)&0xFF);				//0x123456>>8=0x1234&0xFF=0x34
	spi_sendbyte(addr&0xFF);		//0x123456&0xFF=0x56
	
	
	//发送需要写入的数据
	while(len--)
	{
		*pbuf = spi_sendbyte(0xFF);  //先将当前的数据给函数使用然后将地址自增到下一位
		*pbuf++;
	}
	//片选拉高停止通信
	CS_OUT()=1;
	

	
}







