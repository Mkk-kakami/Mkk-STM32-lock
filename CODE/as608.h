#ifndef __AS608_H__
#define __AS608_H__

#include "stdint.h"

struct SearchResult
{
	uint16_t pageID;//指纹ID
	uint16_t mathscore;//匹配得分
};

struct SysPara   //模块基本信息
{
	uint16_t AS_max;//指纹最大容量
	uint8_t  AS_level;//安全等级
	uint32_t AS_addr;
	uint8_t  AS_size;//通讯数据包大小
	uint8_t  AS_N;//波特率基数N
};

extern volatile uint16_t USART2_RX_STA;
extern uint32_t AS608_Addr;   //设备地址

uint8_t AS_HandShake(uint32_t *PS_Addr);  //握手
void As608_SendHead_Addr(void);
void As608_SendFlag(uint8_t flag);
void As608_SendLength(int len);
void As608_SendCmd(uint8_t cmd);
void As608_SendCheck(uint16_t check);
uint8_t AS_ReadSysPara(struct SysPara *p);  //读取系统信息   
const char *EnsureMessage(uint8_t ensure) ;  //错误码
void Add_FP(void);
void GPIOB_Init(void);
uint8_t Pass_FP(void);
uint8_t Delet_FP(void);
uint8_t As608_unlock();


//usart2_sendchar


#endif




