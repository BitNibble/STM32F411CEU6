/**********************************************************************
stm32f411ceu6.h
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32F411CEU6
**********************************************************************/
#ifndef STM32F4XX_FAMILY_H
#define STM32F4XX_FAMILY_H

#include "stm32f4_dev.h"
#include "stm32x_gpio.h"
#include "stm32f4_irq.h"

/****************************************/
/*******   1 -> HSI    2->HSE   *********/
#define H_Clock_Source 2
/****   PLL ON -> 1    PLL OFF = 0   ****/
#define PLL_ON_OFF 1
/****************************************/

// Clamping wrappers
#define LIMIT_INC(val, max, min)  ((val) >= (max) ? (min) : (val) + 1)
#define LIMIT_DEC(val, max, min)  ((val) <= (min) ? (max) : (val) - 1)

/************************* Generic UTILS ***************************/
U_word writeHLbyte(uint16_t v);

/************************** TIMER UTILS ******************************/
void TIM_Int(TIM_TypeDef* tim, uint32_t Int_Msk, uint8_t enable);

/************************** I2C UTILS ******************************/
void I2C_SclClock(I2C_TypeDef *i2c, uint32_t scl_hz);

/**************************** ADC UTILS ****************************/
void adc_set_regular_auto(ADC_TypeDef *adc, ADC_RegularTracker *tracker, uint8_t count, ...);
void adc_set_injected_auto(ADC_TypeDef *adc, ADC_InjectTracker *tracker, uint8_t count, ...);

/************************** USART UTILS ***************************/
void Usart_WordLength(USART_TypeDef* usart, uint8_t wordlength);
//void Usart_StopBits(USART_TypeDef* usart, double stopbits);
void Usart_StopBits(USART_TypeDef* usart, USART_StopBits_t stopbits);
void Usart_SamplingMode(USART_TypeDef* usart, uint8_t samplingmode, uint32_t baudrate);

/************************** FPU ENABLE *****************************/
void fpu_enable(void);

#endif
/*** EOF ***/

/******
1º Sequence
2º Scope
	- Library Scope
	- File Scope
	- Function Scope
	- Precedence Scope
3º Pointer and Variable
4º Casting
******/
