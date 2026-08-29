 #ifndef __SPI_H__
 #define __SPI_H__
 
 #include "stm32f4xx.h"  
 #include "sys.h"
 #include "delay.h"
 
 
 
 #define SCLK_CLOCK RCC_AHB1Periph_GPIOB
 #define MISO_CLOCK RCC_AHB1Periph_GPIOB
 #define MOSI_CLOCK RCC_AHB1Periph_GPIOB
 #define   CS_CLOCK RCC_AHB1Periph_GPIOB
 
 #define SCLK_PORT   GPIOB
 #define MISO_PORT   GPIOB
 #define MOSI_PORT   GPIOB
 #define   CS_PORT   GPIOB
 
 #define SCLK_Pin GPIO_Pin_3
 #define MISO_Pin GPIO_Pin_4
 #define MOSI_Pin GPIO_Pin_5
 #define   CS_Pin GPIO_Pin_14
 
 #define SCLK_OUT()  PBout(3)
 #define MISO_IN()   PBin(4)
 #define MOSI_OUT()  PBout(5)
 #define   CS_OUT()  PBout(14)
 
 //0x10000*1+2  0x10000*(1+2)
 #define W25Q128_ADDR(x,y,z) (0x10000*(x)+0x1000*(y)+0x100*(z))
 
extern void Spi_Gpio_Init(void);
extern uint16_t w25q128_readID(void);
 
 
 
extern void w25q128_sectorErase(uint32_t addr);
extern void w25q128_chipErase(uint32_t addr);
extern void w25q128_writeData(uint32_t addr,uint8_t *pbuf,uint32_t len);
extern void w25q128_readData(uint32_t addr,uint8_t *pbuf,uint32_t len)	;
 
 
 
 
 
 
 
 
 
 
 
 
 #endif
 
 
 
 
 