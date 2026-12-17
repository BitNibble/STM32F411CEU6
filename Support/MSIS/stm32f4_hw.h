/**********************************************************************
stm32f4_hw.h
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32F4 Family
**********************************************************************/
#ifndef STM32F4_HW_H
#define STM32F4_HW_H

#include <stm32f4xx.h>

#define ZERO 0
#define ONE 1UL
#define TWO 2UL
#define NIBBLE_BITS 4UL
#define BYTE_BITS 8UL
#define DBYTE_BITS 16UL
#define WORD_BITS 32UL
#define DWORD_BITS 64UL

typedef union{
	struct UN8bit{
		uint8_t bit0:1;
		uint8_t bit1:1;
		uint8_t bit2:1;
		uint8_t bit3:1;
		uint8_t bit4:1;
		uint8_t bit5:1;
		uint8_t bit6:1;
		uint8_t bit7:1;
	}par;
	uint8_t var;
}U_byte;

typedef union{
	struct UN16bit{
		uint8_t l;
		uint8_t h;
	}par;
	uint16_t var;
}U_dbyte;

typedef union{
	struct UN32bit{
		uint16_t l;
		uint16_t h;
	}par;
	uint32_t var;
}U_word;

typedef union{
	struct UN64bit{
		uint32_t l;
		uint32_t h;
	}par;
	uint64_t var;
}U_dword;

/*** DEV PERIPHERAL BLOCKS ***/
typedef const struct {
	NVIC_Type*      nvic;
	SCB_Type*       scb;
	SCnSCB_Type*    scnscb;
	SysTick_Type*   systick;
	DWT_Type*       dwt;
	ITM_Type*       itm;
	TPI_Type*       tpi;
	MPU_Type*       mpu;
	FPU_Type*       fpu;
	CoreDebug_Type* coredebug;
	RCC_TypeDef*    rcc;
	FLASH_TypeDef*  flash;
	PWR_TypeDef*    pwr;
	SYSCFG_TypeDef* syscfg;
	EXTI_TypeDef*   exti;
	CRC_TypeDef*    crc;
	IWDG_TypeDef*   iwdg;
	WWDG_TypeDef*   wwdg;
	DBGMCU_TypeDef* dbgmcu;
	RTC_TypeDef*    rtc;
} DEV_core;

typedef const struct {
	GPIO_TypeDef* a;
	GPIO_TypeDef* b;
	GPIO_TypeDef* c;
	#ifdef GPIOD
	GPIO_TypeDef* d;
	#endif
	#ifdef GPIOE
	GPIO_TypeDef* e;
	#endif
	#ifdef GPIOF
	GPIO_TypeDef* f;
	#endif
	#ifdef GPIOG
	GPIO_TypeDef* g;
	#endif
	#ifdef GPIOH
	GPIO_TypeDef* h;
	#endif
} DEV_gpio;

typedef const struct {
	DMA_TypeDef*        dma1;
	DMA_Stream_TypeDef* dma1_stream0;
	DMA_Stream_TypeDef* dma1_stream1;
	DMA_Stream_TypeDef* dma1_stream2;
	DMA_Stream_TypeDef* dma1_stream3;
	DMA_Stream_TypeDef* dma1_stream4;
	DMA_Stream_TypeDef* dma1_stream5;
	DMA_Stream_TypeDef* dma1_stream6;
	DMA_Stream_TypeDef* dma1_stream7;

	#ifdef DMA2
	DMA_TypeDef*        dma2;
	DMA_Stream_TypeDef* dma2_stream0;
	DMA_Stream_TypeDef* dma2_stream1;
	DMA_Stream_TypeDef* dma2_stream2;
	DMA_Stream_TypeDef* dma2_stream3;
	DMA_Stream_TypeDef* dma2_stream4;
	DMA_Stream_TypeDef* dma2_stream5;
	DMA_Stream_TypeDef* dma2_stream6;
	DMA_Stream_TypeDef* dma2_stream7;
	#endif
} DEV_dma;

typedef const struct {
	/* Advanced */
	TIM_TypeDef* tim1;
	#ifdef TIM8
	TIM_TypeDef* tim8;
	#endif
	/* General Purpose */
	TIM_TypeDef* tim2;
	TIM_TypeDef* tim3;
	TIM_TypeDef* tim4;
	TIM_TypeDef* tim5;
	#ifdef TIM9
	TIM_TypeDef* tim9;
	#endif
	#ifdef TIM10
	TIM_TypeDef* tim10;
	#endif
	#ifdef TIM11
	TIM_TypeDef* tim11;
	#endif
} DEV_tim;

typedef const struct {
	USART_TypeDef* usart1;
	USART_TypeDef* usart2;
	#ifdef USART3
	USART_TypeDef* usart3;
	#endif
	#ifdef UART4
	USART_TypeDef* uart4;
	#endif
	#ifdef UART5
	USART_TypeDef* uart5;
	#endif
	#ifdef USART6
	USART_TypeDef* usart6;
	#endif
} DEV_usart;

typedef const struct {
	SPI_TypeDef* spi1;
	SPI_TypeDef* spi2;
	SPI_TypeDef* spi3;
	#ifdef SPI4
	SPI_TypeDef* spi4;
	#endif
	#ifdef SPI5
	SPI_TypeDef* spi5;
	#endif
	#ifdef I2S2ext
	SPI_TypeDef* i2s2ext;
	#endif
	#ifdef I2S3ext
	SPI_TypeDef* i2s3ext;
	#endif
} DEV_spi;

typedef const struct {
	I2C_TypeDef* i2c1;
	I2C_TypeDef* i2c2;
	I2C_TypeDef* i2c3;
} DEV_i2c;

typedef const struct {
	ADC_TypeDef*        adc1;
	#ifdef ADC2
	ADC_TypeDef*        adc2;
	#endif
	#ifdef ADC3
	ADC_TypeDef*        adc3;
	#endif
	ADC_Common_TypeDef* adc1_common;
} DEV_adc;

typedef const struct {
	#ifdef SDIO
	SDIO_TypeDef*               sdio;
	#endif
	#ifdef USB_OTG_FS
	USB_OTG_GlobalTypeDef*      usb_otg_global;
	USB_OTG_DeviceTypeDef*      usb_otg_device;
	USB_OTG_INEndpointTypeDef*  usb_otg_inendpoint;
	USB_OTG_OUTEndpointTypeDef* usb_otg_outendpoint;
	USB_OTG_HostTypeDef*        usb_otg_host;
	USB_OTG_HostChannelTypeDef* usb_otg_hostchannel;
	#endif
} DEV_ext;

#endif
/*** EOF ***/

