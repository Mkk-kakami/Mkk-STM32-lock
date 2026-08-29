#include "key.h"
#include "sys.h"
#include "delay.h"
#include "flash.h"
#include "oled.h"
#include "string.h"


extern struct PASS flash_pass;



//使用引脚：
//行：R1，R2，R3，R4    PC8,PC6,PD7,PD6
//列：C1，C2，C3，C4	   PC11,PE5,PA6,PG9

void Key16_Init(void)
{
    //使能时钟对应引脚时钟A，C，D，E，G
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
	
	//初始化引脚
	GPIO_InitTypeDef GPIO_InitStruct={0};
	
	//设置“行”引脚”输入模式“：PC8,PC6,PD7,PD6
	GPIO_InitStruct.GPIO_Mode=  GPIO_Mode_IN	;	//输入模式
	GPIO_InitStruct.GPIO_OType= GPIO_OType_PP	;	//推挽模式
	GPIO_InitStruct.GPIO_PuPd=  GPIO_PuPd_UP	;	//输入端需要上拉电阻
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_8	;   //对应”列“引脚 PC8
	GPIO_Init(GPIOC,&GPIO_InitStruct);	//给对应引脚初始化
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_6	;   //对应”列“引脚 PC6
	GPIO_Init(GPIOC,&GPIO_InitStruct);	//给对应引脚初始化
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_7	;   //对应”列“引脚 PD7
	GPIO_Init(GPIOD,&GPIO_InitStruct);	//给对应引脚初始化
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_6	;   //对应”列“引脚 PD6
	GPIO_Init(GPIOD,&GPIO_InitStruct);	//给对应引脚初始化
	
	//设置”列“引脚”输出模式“：PC11,PE5,PA6,PG9
	GPIO_InitStruct.GPIO_Mode=	GPIO_Mode_OUT	;	//输出模式
	GPIO_InitStruct.GPIO_OType= GPIO_OType_PP	;	//推挽模式
	GPIO_InitStruct.GPIO_PuPd=  GPIO_PuPd_NOPULL	;	//输出不需要上下拉
	GPIO_InitStruct.GPIO_Speed= GPIO_Fast_Speed		;	//输出速度
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_11	;   //对应”列“引脚 PC11
	GPIO_Init(GPIOC,&GPIO_InitStruct);	//给对应引脚初始化
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_5	;   //对应”列“引脚 PE5
	GPIO_Init(GPIOE,&GPIO_InitStruct);	//给对应引脚初始化
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_6	;   //对应”列“引脚 PA6
	GPIO_Init(GPIOA,&GPIO_InitStruct);	//给对应引脚初始化
	
	GPIO_InitStruct.GPIO_Pin=   GPIO_Pin_9	;   //对应”列“引脚 PG9
	GPIO_Init(GPIOG,&GPIO_InitStruct);	//给对应引脚初始化
		
    
}

char get_key_board(void)
{
	//列：PC11,PE5,PA6,PG9
	//行：PC8,PC6,PD7,PD6
	
    //C1-S1,S5,S9,S13  PC11-PC8,PC6,PD7,PD6
	//PC11
    PCout(11) = 0;
    PEout(5)  = 1;
    PAout(6)  = 1;
    PGout(9)  = 1;
    Delay_ms(2);
	
    //PC8,PC6,PD7,PD6
    if( PDin(6) == 0 ) return '1';
    else if( PDin(7) == 0 ) return '2';
    else if( PCin(6) == 0 ) return '3';
    else if( PCin(8) == 0 ) return 'A';
	
    //C2-S2,S6,S10,S14  PE5-PC8,PC6,PD7,PD6  
	//PE5
    PCout(11) = 1;
    PEout(5)  = 0;
    PAout(6)  = 1;
    PGout(9)  = 1;
    Delay_ms(2);
	
    //PC8,PC6,PD7,PD6
    if( PDin(6) == 0 ) return '4';
    else if( PDin(7) == 0 ) return '5';
    else if( PCin(6) == 0 ) return '6';
    else if( PCin(8) == 0 ) return 'B';
	
    //C1-S1,S5,S9,S13  PC11-PC8,PC6,PD7,PD6
	//PC11
    PCout(11) = 1;
    PEout(5)  = 1;
    PAout(6)  = 0;
    PGout(9)  = 1;
    Delay_ms(2);
	
    //PC8,PC6,PD7,PD6
    if( PDin(6) == 0 ) return '7';
    else if( PDin(7) == 0 ) return '8';
    else if( PCin(6) == 0 ) return '9';
    else if( PCin(8) == 0 ) return 'C';
	
    //C1-S1,S5,S9,S13  PC11-PC8,PC6,PD7,PD6
	//PC11
    PCout(11) = 1;
    PEout(5)  = 1;
    PAout(6)  = 1;
    PGout(9)  = 0;
    Delay_ms(2);
	
    //PC8,PC6,PD7,PD6
    if( PDin(6) == 0 ) return 'x';   //删除上一个
    else if( PDin(7) == 0 ) return '0';
    else if( PCin(6) == 0 ) return 'o'; //清空
    else if( PCin(8) == 0 ) return 'y'; //确定
 
    return 'N';
}

static char ibuf[6]={0};

//按键输入
uint8_t Key_unlock()
{
	//KEY
	static uint32_t key_sta=0;    //按键状态标志
	static char key_old=0;
	static int i=0;	
	char key_cur=0;	
	int j=0;
	
	//按键识别模块===============================================	
		/* 使用状态机思想得到按键的状态 */
		switch(key_sta)
		{
			case 0://获取按下的按键
			{
				key_cur = get_key_board();	

				if(key_cur != 'N' )  
				{
					key_old = key_cur;  //将第一次按下的按钮给记录
					key_sta=1;
				}
			}break;
			
			case 1://确认按下的按键
			{
				key_cur = get_key_board();	
					
				if((key_cur != 'N') && (key_cur == key_old))
				{
					printf("KEY %c Down\r\n",key_cur);
					
					key_sta=2;
				}
			}break;
		
			case 2://获取释放的按键  
			{
				key_cur = get_key_board();	
				if(key_cur == 'N')   //此时已经释放按钮，会返回’N‘
				{	
					if(key_old=='y')
					{
						//1.判断i 2.对比
						if(i<6)
						{
							printf("密码错误\r\n");
							//清空按键记录
							//清空数组
							while(i)ibuf[--i]=0;
							i=0;
							key_sta=0;
							key_old =  'N';
							printf("Currten Inout:");
							for(j=0;j<i;j++)
							{
								printf("%c",ibuf[j]);
							}
							printf("\r\n");
							OLED_ShowString(10,2,(uint8_t*)ibuf,16);
						}
						else
						{
							//开始对比
							uint8_t num=0;
						    uint8_t subject=0;
							for(num=0;num<i;num++)
							{
								//循环对比
								if(ibuf[num]!=flash_pass.pbuf[num])
								{
									printf("password error!\r\n");
									subject=1;
									break;
								}
							}
							if(subject==1)
							{
								printf("error!\r\n");
								key_sta=0;
								key_old =  'N';	
								while(i)ibuf[--i]=0;
								i=0;
								OLED_ShowString(10,2,(uint8_t*)ibuf,16);
							}
							else
							{
								printf("Key PASS!\r\n");
								key_sta=0;
								key_old =  'N';	
								//清空数组
								while(i)ibuf[--i]=0;
								i=0;
								OLED_ShowString(10,2,(uint8_t*)ibuf,16);
								return 1;    //返回1是按键解锁
							}
						}
					}
					else if(key_old=='x')
					{
						if(i>0)
						{
							//回退
							ibuf[--i]=0;
							
						}
						//清空按键记录
						key_sta=0;
						key_old =  'N';
						printf("Currten Inout:");
						for(j=0;j<i;j++)
						{
							printf("%c",ibuf[j]);
						}
						printf("\r\n");
						OLED_ShowString(10,2,(uint8_t*)ibuf,16);
					}
					else if(key_old=='o')
					{
						//清空数组
						while(i)ibuf[--i]=0;
						i=0;
						key_sta=0;
						key_old =  'N';
						printf("Currten Inout:");
						for(j=0;j<i;j++)
						{
							printf("%c",ibuf[j]);
						}
						printf("\r\n");
						OLED_ShowString(10,2,(uint8_t*)ibuf,16);
					}
					else
					{
						printf("KEY %c Up\r\n",key_old);
							//将数据存入数组中
						if(i<6&&key_old!='N')
						{
							ibuf[i]=key_old,i++;
							//此处写入消息队列

						}
						   //此处获取key放到oled
						printf("Currten Inout:");
						
						for(j=0;j<i;j++)
						{
							printf("%c\r\n",ibuf[j]);
						}
						OLED_ShowString(10,2,(uint8_t*)ibuf,16);

						printf("\r\n");
						key_sta=0;
						key_old =  'N';
					}
				}
			}break;
		
			default:break;
		}
	return 0;
}

