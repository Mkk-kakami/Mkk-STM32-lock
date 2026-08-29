#include "rc522.h"
#include "stm32f4xx.h"    
#include "sys.h"
#include "stdint.h"
#include "Delay.h"


//miso：PE9
//mosi：PE7
//sclk：PD0
//sda(cs)：PD14
//gnd：PE13
//rst：PE15
//vdd：PD9

//RC522的发送的地址要求7位是读或写标志，1-6位是地址，0位是0

//MFRC522数据区
uint8_t  mfrc552pidbuf[18];
uint8_t  card_pydebuf[2];
uint8_t  card_numberbuf[5];
uint8_t  card_key0Abuf[6]={0xff,0xff,0xff,0xff,0xff,0xff};
uint8_t  card_writebuf[16]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
//Key A (6字节)     控制位(4字节)  备用   Key B (6字节)
uint8_t  card_readbuf[18];


void Rc_Spi_Init()
{
	
	//使能对应端口时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD|RCC_AHB1Periph_GPIOE, ENABLE);
	
	//配置外设参数
	//定义一个外设参数结构体
	GPIO_InitTypeDef GPIO_InitStruct={0};
	
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN; //输入模式
	GPIO_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL; //上拉
	GPIO_InitStruct.GPIO_Pin=MISO_Pin ;     //MISO
	GPIO_Init(MISO_PORT,&GPIO_InitStruct);  
	
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_OUT;  //输出模式
	GPIO_InitStruct.GPIO_OType=GPIO_OType_PP; //推挽模式
	GPIO_InitStruct.GPIO_PuPd=GPIO_PuPd_UP;  //电路选择上拉（推挽不需要上下拉电阻）
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_25MHz;  //高速
	
	GPIO_InitStruct.GPIO_Pin=RST_Pin ;  //RST
	GPIO_Init(RST_PORT,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_9 ;  //VCC
	GPIO_Init(GPIOD,&GPIO_InitStruct);	
	
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_13 ;  //GND
	GPIO_Init(GPIOE,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Pin=SCLK_Pin ;  //SCLK
	GPIO_Init(SCLK_PORT,&GPIO_InitStruct);

	GPIO_InitStruct.GPIO_Pin=MOSI_Pin ;  //MOSI
	GPIO_Init(MOSI_PORT,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Pin=CS_Pin ;  //CS
	GPIO_Init(CS_PORT,&GPIO_InitStruct);
	

	
	CS_OUT=1;	  	//空闲状态
    SCLK_OUT=0;     //休闲状态
	PDout(9)=1;     //上拉供电VDD
	PEout(13)=0;    //拉低当GND
	
}

//发送数据
void Spi_Send(uint8_t value)
{
	uint8_t i;    
	
	SCLK_OUT=0;
	for(i=0;i<8;i++)
	{
		if(value & (0x01<<(7-i)))
		{
			MOSI_OUT=1;
		}
		else
		{
			MOSI_OUT=0;
		}
		
		Delay_us(5);
		
		//上升沿
		SCLK_OUT=1;
		Delay_us(5);
		
		SCLK_OUT=0;
	}
}

//接收数据
uint8_t Spi_Receive(void)
{
	uint8_t i,ret_data=0x00;     //!!!!!!!!!!!!!!!必须初始化
	SCLK_OUT=0;
	for(i=0;i<8;i++)
	{
//		MOSI_OUT=0;
//		Delay_us(2);
		
		SCLK_OUT=1;
		Delay_us(2);
		
		//高电平区间合成数据
		if(MISO_IN==1)
		{
			ret_data |= (0x01<<(7-i));
		}
		SCLK_OUT=0;
	}
	return ret_data;
}


//写入寄存器
void Rc522_Write(uint8_t addr,uint8_t value)
{
	//写格式 写入0开头，结尾0
	//读格式 读1开头，结尾0
	//默认SCLK休闲状态，0
	//SCLK默认空闲状态，可以对片选CS引脚可以操作
	CS_OUT=0;
	Spi_Send((addr<<1)&0x7E);
	Spi_Send(value);
	CS_OUT=1;
}

//读取寄存器
uint8_t Rc522_Read(uint8_t addr)
{
	uint8_t value;
	CS_OUT=0;
	Spi_Send(((addr<<1)&0x7E)|0x80);
	value=Spi_Receive();
	CS_OUT=1;
	return value;
}

//置位寄存器
void Set_Bit(uint8_t addr,uint8_t mask)
{
		uint8_t temp=0;
		temp=Rc522_Read(addr);  //获取当前寄存器的数据
		Rc522_Write(addr,temp | mask);  //置位，但是不影响之前的设置
}

//清位寄存器
void Clear_Bit(uint8_t addr,uint8_t mask)
{
	uint8_t temp=0;
	temp =Rc522_Read(addr);
	Rc522_Write(addr,temp&(~mask));
}


//打开天线
void Atenna_Open(void)
{
	uint8_t temp;
	temp=Rc522_Read(0x14);//读取寄存器看看是否天线是否已经开启
	if((temp&0x03)==0)
	{
		Set_Bit(0x14,0x03);
	}
}

//关闭天线
void Atenna_Off(void)
{
	Clear_Bit(0x14,0x03);
}

//复位MFRC522
void RC522_Reset(void)
{
	//硬件复位
	RST_OUT=1;  //拉高复位引脚正常运作
	Delay_us(1);
	RST_OUT=0;  //拉低关机
	Delay_us(1);
	RST_OUT=1;;  //拉高运作
	Delay_us(1);
	//软件复位
	Rc522_Write(0x01,0x0F);

}






//初始化RC522
void Rc522_Init(void)
{
	Rc_Spi_Init();
	RC522_Reset();
	Delay_ms(10);
	//设置RC522自带定时器防止超时卡死
	Rc522_Write(0x2A,0x8D);   //定时器模式设置，以及预分频高4位值设置
	Rc522_Write(0x2B,0x3E);   //预分频值的低8位设置
	Rc522_Write(0x2C,0x00);   //定时器重装载值高八位
	Rc522_Write(0x2D,0x32);	  //定时器重装载值低八位0x32
	Rc522_Write(0x15,0x40);   //100%ASK  
	Rc522_Write(0x11,0x3D);   //CRC初始值0x6363	 高位是是否在发送数据前检测RF场
	Rc522_Write(0x01,0x00);	  //将RC522设置为空闲状态，结束所有命令待机
	//Rc522_Write(0x26, 0x7F);    //RxGain = 48dB调节卡感应距离  

	Atenna_Open();  //打开天线
	

}


//与MIFARE卡交互
uint8_t Rc522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen, uint8_t *backData, uint16_t *backLen)
{  					
	uint8_t status =MI_ERR;
	uint8_t irqEn=0x00;
	uint8_t waitIRq=0x00;
	uint8_t lastBits;
	uint8_t n;
	uint16_t i;
	
	switch(command)   //选中操作的寄存器
	{
		case 0x0E:    //认证卡密
			irqEn = 0x12;   //认证时间短，不用开
		  waitIRq = 0x10;
		break;
		
		case 0x0C: //发送FIFO中数据
			irqEn = 0x77;    //其中包括高低电平警告，也就是天线异常检测
			waitIRq = 0x30;
		break;
		
		default:
			break;
	}
	//
	Rc522_Write(0x02,irqEn | 0x80); //设置中断开启，这个0x80最高位是总闸，其他是小分闸
	Clear_Bit(0x04,0x80);   //清空中断标志位
	Set_Bit(0x0A,0x80);    //初始化FIFO缓冲区
	Rc522_Write(0x01,0x00);  //终止当前正在进行的命令进入空闲状态
	//====已完成中断设置，中断标志，FIFO，命令初始化
	for(i=0;i<sendLen;i++)
	{
		//写入数据到FIFO缓冲区
		Rc522_Write(0x09,sendData[i]);   //将数据写入FIFO缓冲区,低位开始发送,只需要正常写入数组	
	}
	//执行命令读卡器的认证或者将FIFO缓冲区数据发到天线并在发送完成后自动机会接收器
	Rc522_Write(0x01,command);
	//通过天线发送数据给MIFARE卡
	if(command==0x0C)
	{
		Set_Bit(0x0D,0x80);  //这个发送只有在收发命令之后有效也就是上面的command
	}	
	//等待数据接收完毕
	i=10000;    //根据时钟频率调整，操作M1卡最大等待时间25ms（固定最大）
	do
	{
		n=Rc522_Read(0x04);   //读取中断标志
		i--;
	}while((i!=0)&&!(n&0x01)&&!(n&waitIRq));	//i=0计时结束，n&0x01！=0定时器超时，n&waitIRq！=0；有响应
	printf("定时i:%d ； n=%#x\r\n",i,n);
	//停止发送
	Clear_Bit(0x0D,0x80);  //为了不改变原来的配置只动开关
	//若在25ms内读到卡
	if(i!=0)
	{
		printf("检测寄存器是否出错\r\n");
		uint8_t abc=Rc522_Read(0x06);
		printf("检测寄存器：%#x\r\n",abc);
		if(!(Rc522_Read(0x06)&0x1B))  //检测错误标志寄存器是否出错,全0就没有
		{
			printf("i--status:%d\r\n",status);
			if(n&irqEn&0x01)  //此处检验的是是否出发了定时器结束中断，如果有就是非零，超时
			{
				//此时=0，无卡
				status = MI_NOTAGERR;		
			}
			if(command==0x0C)  //发送接收数据通信模式
			{
				n=Rc522_Read(0x0A);   //读取FIFO中的字节数
				lastBits=Rc522_Read(0x0C)&0x07;  //取低位Rx，看看最后字节收了几个位是否为整
				if(lastBits!=0)
				{
					*backLen=(n-1)*8+lastBits;
					//n-1原因：最后一个字节不完整，需要删掉然后直接加位数
				}
				else
				{
					*backLen=n*8;
				}
				if(n==0)
				{
					n=1;
				}
				if(n>MAX_LEN)
				{
					n=MAX_LEN;
				}
				for(i=0;i<n;i++)
				{
					backData[i]=Rc522_Read(0x09);   //将数据读取到缓冲区
					printf("backData[%d]=%#x",i,backData[i]);
				}
				printf("\r\n");
			}
			status=MI_OK;
		}
		else
		{
			status=MI_ERR;
		}
	}
	Rc522_Write(0x0C,0x80);  //关闭定时器
	Rc522_Write(0x01,0x00);  //设置Rc522为空闲状态

	return status;
}  					


//防冲突检测，读取选中卡片的卡序列号,反MI_OK
//原理：rc522通过向磁场发送”开始标志SOF“让MIFARE卡按照自己的UID进行开关保持或者偷取RF场的能量来让RC522检测到电平的变化
//都是同一时间进行，若是有不一样的就是冲突
uint8_t Rc522_Anticoll(uint8_t *serNum)  
{
	uint8_t status;
	uint8_t i;
	uint8_t serNumCheck=0;
	uint16_t unLen;
	Clear_Bit(0x08,0x08);  //关闭加密位，防止上一次读卡还在加密状态读取uid需要明文状态
	Clear_Bit(0x0E,0x80);  //冲突检测寄存器清零，保证数据准确
	Rc522_Write(0x0D,0x00); //对发送的数据帧进行设置
	serNum[0] = 0x93 ;  //防撞指令 
	serNum[1] = 0x20 ;	
	status= Rc522_ToCard(0x0C,serNum,2,serNum,&unLen);  //寄存器地址，发送的数据，数据长度，接收的数据缓冲区，数据长度
	if(status==MI_OK)
	{
		//校验卡序列号
		for(i=0;i<4;i++)  //UID返回的序列是1234字节UID然后BCC校验字节=a^b^c^d
		{
			serNumCheck ^=serNum[i];
		}
		if(serNumCheck!=serNum[i])
		{
			status=MI_ERR;  //如果4个位合起来不等于校验位那就不对
		}
	}
	Set_Bit(0x0E,0x80);  //正常开启检测冲突寄存器
	
	return status;
}

////寻卡指令
uint8_t Rc522_Request(uint8_t command,uint8_t *TagType)
{
	uint8_t status;
	uint16_t backBits;
	Rc522_Write(0x0D,0x07);	  //定义数据帧发送的最后一字节要发送的位数（111，发送7位，因为寻卡指令的最后一字节要求只有7位）
	TagType[0]=command;   //寻卡指令
	status=Rc522_ToCard(0x0C,TagType,1,TagType,&backBits);  //此处用于寻卡而不是普通数据交互
	if(status!=MI_OK || (backBits !=0x10))  //MIFARE卡一般返回的数据帧是16数据+2CRC，但是寻卡返回只有16数据
	{
	status = MI_ERR;
	}
	return status;
}

//==================================================


//计算校验码
void Calcula_CRC(uint8_t *CRC_data,uint8_t len,uint8_t *CRC_result)
{
	uint8_t i;
	uint8_t n;
	Clear_Bit(0x05,0x04);  //初始化CRC处理完成标志，防止误判
	Set_Bit(0x0A,0x80);	//初始化FIFO缓冲区
	Rc522_Write(0x01,0x00);  //结束所有命令，使Rc522待机
	//写入数据到FIFO
	for(i=0;i<len;i++)
	{
		Rc522_Write(0x09,CRC_data[i]);
	}
	//计算CRC
	Rc522_Write(0x01,0x03);  //激活CRC协处理器或执行自测试
	i=10000;
	do
	{
		n=Rc522_Read(0x05);
		i--;
	}while((i!=0)&&!(n&0x04));    //0x04是CRC运行结束标志位，当n0x04时，结束或者i超时
	//读取CRC结果
	CRC_result[0]=Rc522_Read(0x22);  //存储CRC低位数据
	CRC_result[1]=Rc522_Read(0x21);  //存储CRC高位数据
	printf("CRC[0]:%#x  CRC[1]:%#x\r\n",CRC_result[0],CRC_result[0]);
	Rc522_Write(0x01,0x00);	//待机
}

//选卡   ,返回MIFARE卡内含量
uint8_t Rc522_Select(uint8_t * serNum)
{
	uint8_t i,status,size,buffer[9];
	uint16_t recvBits;
	
	//防冲撞层级1：防冲撞之后到选卡
	buffer[0]=0x93;  //这个要个防冲撞一个指令
	buffer[1]=0x70;
	buffer[6]=0x00;	//重置校验码
	for (i=0; i<4; i++)					
	{
		buffer[i+2] = *(serNum+i);	//buffer[2]-buffer[5]为卡序列号
		buffer[6]  ^=	*(serNum+i);	//卡校验码，为什么循环获取，因为这个校验码是a^b^c^d获取的
	}
	Calcula_CRC(buffer,7,&buffer[7]);  
	//寻卡响应backBits == 0x10 → 16 位 = 2 字节 → 对应 ATQA 帧的 2 字节；
	//防冲撞响应backBits == 0x38 → 56 位 = 7 字节 → 4 字节 UID+1 字节 BCC+2 字节 CRC。
	Clear_Bit(0x08,0x08);  //这个状态寄存器0x08认证之后自动置位,但不会自动清零，为了数据准确，要手动清零
	status=Rc522_ToCard(0x0C,buffer,9,buffer,&recvBits);
	//0~7 位	第 1 字节	SAK 高字节（卡容量）	0x08=1K 卡，0x18=4K 卡，这是你代码取的 size
	//8~15 位	第 2 字节	SAK 低字节（卡类型）	0x08=MIFARE Classic 卡，标识卡的协议类型
	//16~23 位	第 3 字节	校验位 / 保留位	协议预留，通常为 0x00	
	if((status==MI_OK)&&(recvBits==0x18))   //24字节
	{
		size=buffer[0];
	}
	else
	{
	size=0;
	}
	return size;
}

//验证卡片密码
//输入参数authMode--密码验证模式
//					0x60 = 验证A密钥
//					0x61 = 验证B密钥
//					BlockAddr--块地址
//					Sectorkey--扇区密码
//					serNum--卡片序列号4字节
uint8_t Rc522_Auth(uint8_t Mode,uint8_t Block,uint8_t *Key,uint8_t *Num)
{
	uint8_t status,i,buf[12];
	uint16_t recvBits;
	//认证:验证模式+块地址+扇区密码+卡序列号 
	buf[0]=Mode;
	buf[1]=Block;
	for(i=0;i<6;i++)
	{
		buf[i+2]=*(Key+i);  //扇区密码
	}
	for(i=0;i<4;i++)
	{
		buf[i+8] = *(Num+i); //卡序列号
	}
	
	status=Rc522_ToCard(0x0E,buf,12,buf,&recvBits);
	if((status!=MI_OK) || (!(Rc522_Read(0x08)&0x08)))   //如果认证成功statu2reg就会进入加密模式
	{
		status=MI_ERR;
	}
	return status;
}

//写MIFARE块数据
uint8_t MIFARE_Wirte(uint8_t Block,uint8_t *Data)
{
	uint8_t status,i,buf[18];
	uint16_t recvBits;
	buf[0]=0xA0;	//写块指令
	buf[1]=Block;	//块地址
	Calcula_CRC(buf,2,&buf[2]);  //计算CRC
	status=Rc522_ToCard(0x0C,buf,4,buf,&recvBits);  //认证
	if((status!=MI_OK) || (recvBits!=4) || ((buf[0]&0x0F)!=0x0A))  //?????为什么字节是4：协议规定写块发4字节过去，返回简短的4bit过来
	{
		status=MI_ERR;
	}
	if(status==MI_OK)   //认证完毕
	{
		printf("认证完毕\r\n");
		for(i=0;i<16;i++)
		{
			buf[i]=*(Data+i);  //向FIFO写入16Byte数据
		}
		Calcula_CRC(buf,16,&buf[16]);  //计算CRC
		
		status=Rc522_ToCard(0x0C,buf,18,buf,&recvBits);  //发送数据
		if((status != MI_OK) || (recvBits != 4) || ((buf[0] & 0x0F)!=0x0A))
		{
			status=MI_ERR;
		}
	}
	return status;
}

//读块数据
uint8_t MIFARE_Read(uint8_t Block,uint8_t *RecvData)
{
	uint8_t status;
	uint16_t unLen;
	
	RecvData[0]=0x30;  //读块指令
	RecvData[1]=Block; //块号
	Calcula_CRC(RecvData,2,&RecvData[2]);
	status=Rc522_ToCard(0x0C,RecvData,4,RecvData,&unLen);
	if((status!= MI_OK) || (unLen!=0x90))
	{
		status = MI_ERR;
	}
	return status;
}

//功能描述命令卡片进入休眠状态
void MIFARE_Sleep(void) 
{    
	u16 unLen;     
	u8  buff[4];
	//       
	buff[0] = 0x50;     
	buff[1] = 0;     
	Calcula_CRC(buff, 2, &buff[2]);       
	Rc522_ToCard(0x0C, buff, 4, buff,&unLen);
}



//测试函数
uint8_t Rc522_Test(void)
{
	printf("开始测试\r\n");
	uint8_t i,j,status,card_size;
	status=Rc522_Request(0x52, card_pydebuf);  //寻卡
	printf("寻卡完毕,status=%d\r\n",status);
	if(status==0)  //读到卡
	{
		printf("防撞处理\r\n");
		status=Rc522_Anticoll(card_numberbuf);  //防撞处理获取UID,参数是存放UID的缓冲区
		//选卡绑定通信,顺便获取卡容量
		printf("选卡......\r\n");
		card_size=Rc522_Select(card_numberbuf);  //在防撞处理获取了UID,开始选卡通信
		printf("认证......\r\n");
		Rc522_Auth(0x60,4,card_key0Abuf,card_numberbuf);	//认证卡密
//		printf("写卡......\r\n");
//		status=	MIFARE_Wirte(4,card_writebuf);		//写卡
		printf("读卡......\r\n");
		status= MIFARE_Read(4,card_readbuf);   //读卡
		//卡片休眠
		//MIFARE_Sleep();
		//显示卡类型
		printf("卡类：%#x %#x \r\n",card_pydebuf[0],card_pydebuf[1]);
		
		//卡序列号，最后一字节是校验码
		printf("卡序列号");
		for(i=0;i<4;i++)
		{
			printf("%#x",card_numberbuf[i]);
		}
		printf("\r\n");
		
				//卡容量显示，单位为Kbits
		printf("卡容量:%dKbits\r\n", card_size);
        
        
		//读卡状态显示，正常为0
		printf("读卡状态:%d\r\n", status);
        
        
		//读一个块的数据显示
        printf("块的数据显示:");
		for(i=0;i<2;i++)		//分两行显示
		{
			for(j=0;j<8;j++)	//每行显示8个
			{
                printf("%#x ", card_readbuf[j+i*8]);
			}
		}
        printf("\r\n");
		if((card_readbuf[1]|card_readbuf[2])==0x3)
		{
			printf("kk打卡\r\n");
			//返回RFID解锁3
			return 3;
		}
	}
	return 0;
}

uint8_t Rc522_unlock()
{
	uint8_t ret=0;
		Rc522_Init();
		//读寄存器0x37版本数据
		ret=Rc522_Test();
	return ret;
}

