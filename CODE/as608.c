#include "as608.h"
#include "stdint.h"
#include "stm32f4xx.h"   
#include "usart2.h"
#include "delay.h"
#include "string.h"
#include "sys.h"
#include "usart.h"
#include "stdlib.h"
#include "timer2.h"

extern volatile uint16_t USART2_RX_STA;
extern volatile uint8_t re_data_buf_2[RECVSIZE_2];  //接收数据数组
extern volatile uint8_t tx_data_buf_2[RECVSIZE_2];  //发送数据数组

struct SysPara As608_pare={0};
struct SearchResult Search_info={0};
uint32_t AS608_Addr = 0xFFFFFFFF;
uint8_t GpioB=0;

void GPIOB_Init(void)
{
	//PB7
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
		
		//配置外设参数
		//定义一个外设参数结构体
		GPIO_InitTypeDef GPIO_InitStruct={0};
		
		GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN;  //输ru模式
		GPIO_InitStruct.GPIO_Pin=GPIO_Pin_7 ;  //目标引脚7
		GPIO_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;  //电路选择浮空（推挽不需要上下拉电阻）
		GPIO_Init(GPIOB,&GPIO_InitStruct);
		
	
}

uint8_t WAK_ReadFinger(void)
{
    return PBin(7);
}



void As608_SendHead_Addr(void)  //发送包头0xEF01
{
	usart2_sendchar(0xEF);
	usart2_sendchar(0x01);
	usart2_sendchar((AS608_Addr>>24)&0xFF);
	usart2_sendchar((AS608_Addr>>16)&0xFF);
	usart2_sendchar((AS608_Addr>>8)&0xFF);
	usart2_sendchar(AS608_Addr&0xFF);
}


void As608_SendFlag(uint8_t flag)	//发送包标识
{
	usart2_sendchar(flag);
}

void As608_SendLength(int len)   //发送包长度：2byte
{
	usart2_sendchar(len>>8);
	usart2_sendchar(len);
}

void As608_SendCmd(uint8_t cmd)	//发送指令码，1byte
{
	usart2_sendchar(cmd);
}

void As608_SendCheck(uint16_t check)	//发送校验和
{
	usart2_sendchar((uint8_t)check>>8);
	usart2_sendchar((uint8_t)(check&0xFF));
}


//通信连接握手
uint8_t AS_HandShake(uint32_t *PS_Addr)  //设备地址
{
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x0007);
	As608_SendCmd(0x13);
	usart2_sendchar(0x00);
	usart2_sendchar(0x00);
	usart2_sendchar(0x00);
	usart2_sendchar(0x00);
	As608_SendCheck(0x1B);
	Delay_ms(200);
	if(USART2_RX_STA&0X8000)//接收到数据,检查最后一位
	{		
		if(//判断是不是模块返回的应答包				
					re_data_buf_2[0]==0XEF   //包头  
				&&re_data_buf_2[1]==0X01     //包头
				&&re_data_buf_2[6]==0X07	//应答位
				&&re_data_buf_2[9]==0X00     //确认码
			)
			{
				*PS_Addr=(re_data_buf_2[2]<<24) + (re_data_buf_2[3]<<16)
								+(re_data_buf_2[4]<<8) + (re_data_buf_2[5]);
				USART2_RX_STA=0;
				printf("sssssssssssssssssssssssssss\r\n");
				printf("re_data_buf_2[0]=%#x  ",re_data_buf_2[0]);
				printf("re_data_buf_2[1]=%#x  ",re_data_buf_2[1]);
				printf("re_data_buf_2[9]=%#x\r\n",re_data_buf_2[9]);
				return 0;   //成功
			}
		USART2_RX_STA=0;					
	}
    //失败
	printf("re_data_buf_2[0]=%#x  ",re_data_buf_2[0]);
	printf("re_data_buf_2[1]=%#x  ",re_data_buf_2[1]);
	printf("re_data_buf_2[6]=%#x\r\n",re_data_buf_2[6]);
	return 1;
}

//判断超时，TIM是串口开始接收就判断，没接收到数据就不开始
//这个是直接判断中断接收是否在一定时间接收数据
//返回数据包首地址
uint8_t *JudgeStr(uint16_t wait_time)
{
	uint8_t *data;
	USART2_RX_STA=0;
	while(--wait_time)
	{
		Delay_ms(1);
		if(USART2_RX_STA&0x8000) //接收完成
		{
			printf("接收完成\r\n");
			if(USART2_RX_STA>=7 && re_data_buf_2[0]==0xef&&re_data_buf_2[1]==0x01&&re_data_buf_2[6]==0x07)
			{
				data=(uint8_t*)re_data_buf_2;
				USART2_RX_STA=0;
				return data;
			}
			USART2_RX_STA=0;
		}
	}
	printf("数据发送超时\r\n");
	return NULL;
}

//读取系统参数
uint8_t AS_ReadSysPara(struct SysPara *p)
{
    uint8_t ensure;
	uint8_t *data;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);//命令包标识
	As608_SendLength(0x03);
	As608_SendCmd(0x0F);
	As608_SendCheck(0x13);
	data=JudgeStr(1000);   //等待数据传输，超时响应
	if(data)
	{
		uint8_t n=0;
		for(n=0;n<32;n++)
		{
			printf("Data[%d]='%#x'",n,data[n]);
		}
		//模块的手册不准，此模块用的是16位，所以1字=2字节而不是32位的4字节
		ensure = data[9];   //应答码
		p->AS_max = (data[14]<<8)+data[15];    //指纹容量
		p->AS_level = data[17];		//安全等级
		p->AS_addr=(data[18]<<24)+(data[19]<<16)+(data[20]<<8)+data[21];
		p->AS_size= data[23];  //数据包大小
		p->AS_N = data[25];   //波特率系数
	}		
	else
		ensure=0xff;
	if(ensure==0x00)
	{
		printf("\r\n模块最大指纹容量=%d",p->AS_max);
		printf("\r\n对比等级=%d",p->AS_level);
		printf("\r\n地址=%x",p->AS_addr);
		printf("\r\n波特率=%d",p->AS_N*9600);
	}
	else 
			printf("\r\n%s",EnsureMessage(ensure));
	return ensure;
}

//录入指纹图像
uint8_t Get_Image(void)
{
	uint8_t ensure=0;
	uint8_t *data;
	uint16_t kk=0;
	//包头//芯片地址//包标识//长度//指令码//校验码
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x03);
	As608_SendCmd(0x01);
	As608_SendCheck(0x05);
	data=JudgeStr(5000);
	
	for(kk=0;kk<13;kk++)
	{
		printf("data[%d]=%#x",kk,data[kk]);
	}
	printf("\r\n");
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}
	return ensure;
}

//生成指纹特征
uint8_t Gen_Char(uint8_t buf_id)
{
	uint8_t ensure=0;
	uint8_t *data;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x04);
	As608_SendCmd(0x02);
	usart2_sendchar(buf_id);  //发送缓冲区号0x01/0x02
	As608_SendCheck(0x07+buf_id);
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}
	return ensure;
}

//对比指纹特征
uint8_t Match_FP(void)
{
	uint8_t ensure=0;
	uint8_t *data;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x03);
	As608_SendCmd(0x03);
	As608_SendCheck(0x07);
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}
	return ensure;
}

//生成指纹模板，合并特征
uint8_t FP_RegModel(void)
{
	uint8_t ensure;
	uint8_t *data;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x03);
	As608_SendCmd(0x05);
	As608_SendCheck(0x09);
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}
	return ensure;
}

//读取指纹个数
uint16_t Get_Num(void)
{
	uint8_t ensure;
	uint8_t *data;
	uint16_t num;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x03);
	As608_SendCmd(0x1d);
	As608_SendCheck(0x0021);
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
		if(ensure==0x00)
		{
			//返回个数
			num=(data[10]<<8)+data[11];
			return num;
		}
	}
	else
	{
		ensure=0xff;
	}
	return ensure;

}

//存储指纹
uint8_t FP_Store(uint8_t buf_id,uint16_t fp_id)
{
	uint16_t num=0;
	uint8_t *data;
	uint8_t ensure=0;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x0006);
	As608_SendCmd(0x06);
	usart2_sendchar(buf_id);
	usart2_sendchar((fp_id>>8)&0xff);
	usart2_sendchar(fp_id&0xff);
	num=0x01+0x06+0x06+buf_id+(((fp_id>>8)&0xff)+(fp_id&0xff));
	As608_SendCheck(num);
	data=JudgeStr(2000);
	
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}
	return ensure;
}

//高速搜索指纹
uint8_t Search_FP(uint8_t buf_id,uint16_t start_page_id,uint8_t page_num,struct SearchResult *p)
{
	uint8_t ensure=0;
	uint8_t *data=NULL;
	uint16_t total=0;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x0008);
	As608_SendCmd(0x1b);
	usart2_sendchar(buf_id);  //缓冲区id
	usart2_sendchar((start_page_id>>8)&0xff);
	usart2_sendchar(start_page_id&0xff);
	usart2_sendchar((page_num>>8)&0xff);
	usart2_sendchar(page_num&0xff);
	total=0x01+0x08+0x1b+buf_id+(((start_page_id>>8)&0xff)+(start_page_id&0xff)+(((page_num>>8)&0xff)+(page_num&0xff)));
	As608_SendCheck(total);
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
		p->pageID=(data[10]<<8)+data[11]; //页码
		p->mathscore=(data[12]<<8)+data[13]; //得分
	}
	else
	{
		ensure=0xff;
	}

	return ensure;
	
}

//清空指纹库
uint8_t Empty_FP(void)
{
	uint8_t ensure=0;
	uint16_t check_num=0;
	uint8_t *data;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x0003);
	As608_SendCmd(0x0d);
	As608_SendCheck(0x01+0x03+0x0d);
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}

	return ensure;
}

//删除个别指纹，从ID号开始删除N个
uint8_t delete_design(uint16_t id,uint16_t n)
{
	uint8_t ensure=0;
	uint8_t *data;
	As608_SendHead_Addr();
	As608_SendFlag(0x01);
	As608_SendLength(0x0007);
	As608_SendCmd(0x0c);
	usart2_sendchar((id>>8)&0xff);
	usart2_sendchar(id&0xff);
	usart2_sendchar((n>>8)&0xff);
	usart2_sendchar(n&0xff);
	As608_SendCheck(0x01+0x07+0x0c+(((id>>8)&0xff)+(id&0xff))+(((n>>8)&0xff)+(n&0xff)));
	data=JudgeStr(2000);
	if(data)
	{
		ensure=data[9];
	}
	else
	{
		ensure=0xff;
	}

	return ensure;
}


//录入指纹
void Add_FP(void)
{
		uint8_t processnum=0;
     	uint8_t ensure=0xff;
	    
	    uint8_t pass_flag=1;
		while(pass_flag)
		{
			GpioB=0;
			switch(processnum)
			{
				case 0:
						printf("\r\n请按指纹\r\n");
					    while(GpioB==0)
						{
							GpioB=WAK_ReadFinger();
							printf("GpioB:%d",GpioB);
							Delay_ms(1000);
						};
						printf("开始识别指纹\r\n");
						printf("GpioB=%d\r\n",GpioB);
						ensure=Get_Image(); //获取应答码00成功，01错误，02无手指，03录入失败
						printf("ensure=%#x\r\n",ensure);
						Delay_ms(2000);
					if(ensure==0x00)
					{
						printf("生成一次特征中...\r\n");
						ensure=Gen_Char(0x01); //生成特征
						if(ensure==0x00)
						{
							printf("生成一次特征成功...\r\n");
							processnum=1;//到第二步
							break;
						}
						else
						{
							printf("生成特征失败...\r\n");
						}
					}
					else
					{
						GpioB=0;
						printf("特征获取导致指纹录入失败\r\n");
					}
					break;
					
				case 1:
					printf("请再次按下指纹...\r\n");
				Delay_ms(2000);
					while(GpioB==0)
					{
						GpioB=WAK_ReadFinger();
						Delay_ms(1000);
						
					};
					printf("GpioB=%d\r\n",GpioB);
					ensure=Get_Image();
					printf("ensure=%#x\r\n",ensure);
					Delay_ms(2000);
					if(ensure==0x00)
					{
						printf("生成二次特征中...\r\n");
						ensure=Gen_Char(0x02); //生成二次特征
						if(ensure==0x00)
						{
							printf("生成二次特征成功...\r\n");
							processnum=2;//到第三步
						}
						else
						{
							printf("生成特征失败...\r\n");
						}
					}
					else
					{
						printf("第二次特征生成失败\r\n");
					}
					break;
					
				case 2:
					printf("对比指纹中...\r\n");
				Delay_ms(2000);
					ensure=Match_FP();
					if(ensure==0x00)
					{
						printf("指纹匹配成功\r\n");
						processnum=3;  //到第四步
					}
					else
					{
						printf("第一次与第二次指纹不匹配，请重试...\r\n");
						processnum=0;
					}
					Delay_ms(1200);
					break;
					
				case 3:
					printf("生成指纹模板中...\r\n");
					ensure=FP_RegModel();
					if(ensure==0x00)
					{
						printf("指纹模板生成成功\r\n");
						processnum=4;  //到第四步
					}
					else
					{
						printf("指纹模板生成失败，请重试...\r\n");
						processnum=0;
					}
					Delay_ms(1200);
					break;
					
				case 4:
					printf("读取当前指纹个数\r\n");
					uint16_t num=Get_Num(); //读取指纹个数
					if(num==0xff)
					{
						printf("读取指纹个数失败，重新录入\r\n");
						processnum=0;
						break;
					}
					else if(num==300)
					{
						printf("指纹已满\r\n");
						processnum=0;
						break;
					}
					printf("当前指纹个数：%d个\r\n",num);
					ensure=FP_Store(0x02,num);
					printf("ensure=%#x\r\n",ensure);
					if(ensure==0x00)
					{
						num=Get_Num(); 
						printf("指纹编号:%d 存储成功，当前指纹个数：%d个\r\n",num-1,num);
						pass_flag=0;
					}
					else
					{
						printf("存储失败\r\n");
					}
					processnum=0;
					break;
	
			}
		}	
}

//刷指纹
uint8_t Pass_FP(void)
{
	GpioB=0;
	uint8_t ensure=0;
	uint8_t pass_id=0;
	
	printf("请按压指纹\r\n");
	//获取图像
	while(!GpioB)
	{
		GpioB=WAK_ReadFinger();
	}
	ensure=Get_Image();
	if(ensure==0x00)
	{
		printf("获取图像成功\r\n");
		//生成第一特征
		ensure=Gen_Char(0x01);
		if(ensure==0x00)
		{
			//在指纹库进行高速搜索对比特征
			ensure=Search_FP(0x01,0,As608_pare.AS_max,&Search_info);
			if(ensure==0x00)
			{
				printf("查找成功：ID-%d 匹配度-%d\r\n",Search_info.pageID,Search_info.mathscore);
				printf("---验证通过，欢迎回家---\r\n");
				pass_id=1;
				GpioB=0;
				return pass_id;
			}
			else
			{
				printf("验证失败，非匹配成员\r\n");
				
			}
		}
		else
		{
			printf("特征生成失败\r\n");
		}
	}
	else
	{
		printf("获取图像失败\r\n");
	}
}


//指纹删除
uint8_t Delet_FP(void)
{
	uint8_t ensure=0;
	uint16_t FP_num=0;
	char act_id[4]={0};
	printf("读取指纹库指纹个数\r\n");
	FP_num=Get_Num();  //此函数里面有一个小bug,当指纹数量跟0xff一样时，会出问题
	printf("当前指纹个数：%d \n 请选择方式：清空指纹库：n=1 \n 个别删除：n=2 \n退出：n=3",FP_num);
	recv_data_buf[0]=0; //清空接收数组第一位
	recv_data_buf[1]=0; //清空接收数组第一位
	while(!(memcmp((const void*)recv_data_buf,(const void*)'#',2)));
	
	act_id[0]=recv_data_buf[0];
	act_id[1]='\0';
	int nn=atoi(act_id);
	printf("act_id=%#x\r\n",nn);
	if(nn==1) //删除全部
	{
		printf("正在清空指纹库...\r\n");
		ensure=Empty_FP();
		if(ensure==0x00)
		{
			printf("清空完毕...\r\n");
			return ensure;
		}
		else
		{
			printf("删除失败,ensure=%#x\r\n",ensure);
			return ensure;
		}
	}
	else if(nn==2)
	{
		unsigned char aa=0;
		unsigned char bb=0;
		recv_data_buf[0]=0;
		recv_data_buf[1]=0;
		printf("输入要开始清空的位置id\r\n");
		while(recv_data_buf[0]==0);
		aa=(unsigned char)recv_data_buf[0];
		printf("需要删除的个数\r\n");
		while(recv_data_buf[0]==0);
		bb=(unsigned char)recv_data_buf[0];
		//指定删除个别模板
		ensure=delete_design((uint16_t)aa,(uint16_t)bb);
		if(ensure==0x00)
		{
			printf("删除成功：%d个",atoi((const char*)bb));
			
			return ensure;
		}
		else
		{
			printf("删除失败,ensure=%#x\r\n",ensure);
			return ensure;
		}
	}
	else if(nn==3)  //取消
	{
		printf("退出\r\n");
		return 0;
	}
	else
	{
		printf("清空指纹库：n=1 \n 个别删除：n=2 \n退出：n=3\r\n");
	}
	return 0;
}









const char *EnsureMessage(uint8_t ensure) 
{
	const char *p;
	switch(ensure)
	{
		case  0x00:
			p="OK";break;		
		case  0x01:
			p="数据包接收错误";break;
		case  0x02:
			p="传感器上没有手指";break;
		case  0x03:
			p="录入指纹图像失败";break;
		case  0x04:
			p="指纹图像太干、太淡而生不成特征";break;
		case  0x05:
			p="指纹图像太湿、太糊而生不成特征";break;
		case  0x06:
			p="指纹图像太乱而生不成特征";break;
		case  0x07:
			p="指纹图像正常，但特征点太少（或面积太小）而生不成特征";break;
		case  0x08:
			p="指纹不匹配";break;
		case  0x09:
			p="没搜索到指纹";break;
		case  0x0a:
			p="特征合并失败";break;
		case  0x0b:
			p="访问指纹库时地址序号超出指纹库范围";
		case  0x10:
			p="删除模板失败";break;
		case  0x11:
			p="清空指纹库失败";break;	
		case  0x15:
			p="缓冲区内没有有效原始图而生不成图像";break;
		case  0x18:
			p="读写 FLASH 出错";break;
		case  0x19:
			p="未定义错误";break;
		case  0x1a:
			p="无效寄存器号";break;
		case  0x1b:
			p="寄存器设定内容错误";break;
		case  0x1c:
			p="记事本页码指定错误";break;
		case  0x1f:
			p="指纹库满";break;
		case  0x20:
			p="地址错误";break;
		default :
			p="模块返回确认码有误";break;
	}
 return p;	
}


uint8_t As608_unlock()
{
	//选择功能：刷指纹，录入，删除
		memset((void*)recv_data_buf,0,10);
		printf("recv_data_buf[0]=%d\r\n",recv_data_buf[0]-'0');
		recv_data_buf[0]=0;
		unsigned char select_num=0;	
		uint8_t pass_id=0;
		printf("选择功能：\n 1.刷指纹\t 2.录入指纹 \t 3.删除指纹\r\n");
		
		while(recv_data_buf[0]==0) Delay_ms(500);
		select_num=(unsigned char)recv_data_buf[0];
		printf("select_num=%c\r\n",select_num);
		
		switch(select_num)
		{
			
			case '1':
				pass_id=Pass_FP();
				if(pass_id==1) //成功
				{
					select_num=0;
					return 2;    //指纹返回2
				}
			break;
			
			case '2':
				Add_FP();
			break;
			
			case '3':
				pass_id=Delet_FP();
			if(pass_id!=0)
			{
				printf("删除失败");
			}
			break;
				
		}
}


















