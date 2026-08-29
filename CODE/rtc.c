#include "rtc.h"
#include "stm32f4xx.h"
//步骤1：使能PWR，关闭写保护

#define BKP 0x12345678


void Rtc_Init(void)
{
//      To enable access to the RTC Domain and RTC registers, proceed as follows:
//        (+) Enable the Power Controller (PWR) APB1 interface clock using the
//            RCC_APB1PeriphClockCmd() function.
//        (+) Enable access to RTC domain using the PWR_BackupAccessCmd() function.
		//使能PWR(RTC备份域控制)时钟
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR,ENABLE);
		//使能RTC寄存器的写操作，允许对RTC域的访问
		PWR_BackupAccessCmd(ENABLE);     //启用或禁用对RTC的域访问
	
	if(RTC_ReadBackupRegister(RTC_BKP0R)!=BKP)   //如果不相等，就是没有初始化过
	{
	
#if 1	
	//选择时钟LSE				启动LSE晶振
	RCC_LSEConfig(RCC_LSE_ON);
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY)!=SET);	//等待晶振LSE启动完毕
	
	//配置RTC使用LSE时钟
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);

#else 

	
	//使用时钟LSI
	 RCC_LSICmd(ENABLE);
 
   /* Wait till LSI is ready */  
   while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);
   
   
   /* Select the RTC Clock Source */
   RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);

#endif

	//使能并且配置RTC初始化
   RCC_RTCCLKCmd(ENABLE);
	RTC_InitTypeDef RTC_InitStruct={0};
	RTC_InitStruct.RTC_HourFormat=RTC_HourFormat_24;//24小时制
	RTC_InitStruct.RTC_SynchPrediv=0xFE;		//同步分频器 255+1
	RTC_InitStruct.RTC_AsynchPrediv= 0x7E ;		//异步分频器127+1      RTC时钟频率32768/128/256 刚好1秒
	RTC_Init(&RTC_InitStruct);
	
	//设置时间
	RTC_TimeTypeDef RTC_TimeStruct={0};
	RTC_TimeStruct.RTC_H12=RTC_H12_AM;	//这个是12小时进制的，前面选的是24小时，所以选什么都可以
	RTC_TimeStruct.RTC_Hours=15;
	RTC_TimeStruct.RTC_Minutes=20;
	RTC_TimeStruct.RTC_Seconds=0;
	RTC_SetTime(RTC_Format_BIN,&RTC_TimeStruct);
	
	//设置日期
	RTC_DateTypeDef RTC_DateStruct={0};
	RTC_DateStruct.RTC_Date=20;
	RTC_DateStruct.RTC_Month=RTC_Month_January;
	RTC_DateStruct.RTC_WeekDay=RTC_Weekday_Tuesday;
	RTC_DateStruct.RTC_Year=26;
    RTC_SetDate(RTC_Format_BIN,&RTC_DateStruct);
	
	//将初始化标志写入后备寄存器
	RTC_WriteBackupRegister(RTC_BKP_DR0,BKP);
	}
}

