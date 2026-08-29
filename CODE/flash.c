#include "flash.h"
#include "stm32f4xx.h"   

//初始化密码&标志位
struct PASS pass_info={ 
						.flag=0xAA,			
						.pbuf={'1','A','2','B','3','C'}
					  };



uint32_t uwStartSector = 0;
uint32_t uwEndSector = 0;
uint32_t uwAddress = 0;
uint32_t uwSectorCounter = 0;


struct PASS flash_pass={0};  //读取Flash内的结构体	
					  
//设置初始密码
void Pwd_Init(void)
{
	
	//读取flash标志位
	Flash_11_read(ADDR_FLASH_SECTOR_11,(char*)&flash_pass,sizeof(struct PASS));
	printf("Flag:%d\r\n",flash_pass.flag);
	int asd=0;
	printf("PassWord:");
	for(asd=0;asd<6;asd++)
	{
		printf("%c",flash_pass.pbuf[asd]);
	}
	printf("\r\n");
	
	if(flash_pass.flag!=pass_info.flag)  //不相等
	{
		printf("PASSWORD_INIT!!\r\n");
		//1.擦除数据
		Flash_11_Erase();
		//2.将初始化 标志，密码 写入flash
		Flash_11_Write(ADDR_FLASH_SECTOR_11,(char*)&pass_info,sizeof(struct PASS));
	}
	
}




//擦除数据
void Flash_11_Erase(void)
{
	//首先要解锁
	FLASH_Unlock();
	
	  //擦除指定扇区编号的数据
     if (FLASH_EraseSector(FLASH_Sector_11, VoltageRange_3) != FLASH_COMPLETE)
     { 
       /* Error occurred while sector erase. 
          User can add here some code to deal with this error  */
			   FLASH_Lock(); 
			   printf("EraseSector error\r\n");
			   return;
		   
     }
	printf("FLASH_EraseSector Success\r\n");
	 
	FLASH_Lock(); 
}
	
//写入数据，只能按字
uint8_t Flash_11_Write(uint32_t addr,char *data,uint32_t len)   //地址，数据，长度
{
	//设置写入目标扇区地址
	uint32_t addr_start=addr;
	uint32_t cnt =0;
	//解锁
	FLASH_Unlock();
	while(cnt<len)
	{
     if (FLASH_ProgramWord(addr_start, *(uint32_t*)&data[cnt]) != FLASH_COMPLETE)  //按字写入数据  标志：内存完成
     {
		//指针不会自动向后偏移，需要自己偏移内存地址
		//uwAddress = uwAddress + 4;      看需求是要写入多少数据
		 //输入不对
		 //上锁
		 FLASH_Lock();
		 return 1;
     }
	 else
	 {
		//此处写入成功,地址自增
		 addr_start+=4;
		 cnt+=4;
	 }
	}
	 //上锁
	FLASH_Lock(); 
	return 0;
}

//读取数据
void Flash_11_read(uint32_t addr,char* buf,uint32_t len)
{
	//获取起始地址
	uint32_t addr_start=addr;
	uint32_t cnt =0;
   
   while (cnt<len)
   {
	   //将指定的地址强转为指针再解引用得到内容
     *(uint32_t *)&buf[cnt] = *(volatile uint32_t*)addr_start;
 
		//读取多个字节也需要将内存地址向后偏移
     addr_start += 4;
	 cnt+=4;
   }  
   return;
}


