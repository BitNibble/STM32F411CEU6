/******************************************************************************
 STM32 FXXX RCC
 Author:   <sergio.salazar.santos@gmail.com>
 License:  GNU General Public License
 Hardware: STM32F411CEU6 / STM32F446RET6
 *******************************************************************************/
#ifndef STM32FXXXRCC_H
#define STM32FXXXRCC_H

/*** Library ***/
#if defined(STM32F411CEUx) || defined(STM32F411xE)
#include "stm32f411ceu6.h"
#elif defined(STM32F446RETx) || defined(STM32F446xx)
	#include "stm32f446ret6.h"
#else
	#error "Unsupported STM32F4 target device"
#endif

/*** Clock Selection Enums ***/
typedef enum {
	RCC_CLK_HSI = 0, RCC_CLK_HSE = 1, RCC_CLK_HSEBYP = 2
} mcu_enable_clk;

typedef enum {
	RCC_HCLK_HSI = 0, RCC_HCLK_HSE = 1, RCC_HCLK_PLL = 2, RCC_HCLK_PLLR = 3
} mcu_select_clk;

typedef enum {
	RCC_CLK_LSI = 0, RCC_CLK_LSE = 1, RCC_CLK_LSEBYP = 2
} rtc_enable_clk;

typedef enum {
	RTC_CLK_LSI = 0, RTC_CLK_LSE = 1, RTC_CLK_HSE = 2
} rtc_select_clk;

/*** RCC Common TypeDefs ***/
typedef struct {
	void (*division)(uint8_t pllm, uint16_t plln, uint8_t pllp, uint8_t pllq);
	void (*enable)(void);
} STM32FXXX_RCC_PLL;

typedef struct {
	void (*enable)(void);
} STM32FXXX_RCC_PLL_I2S;

typedef struct {
	void (*enable)(void);
} STM32FXXX_RCC_PLL_SAI;

/*** RCC Handler TypeDef ***/
typedef const struct {
	void (*prescaler)(uint16_t ahbpre, uint8_t ppre1, uint8_t ppre2,
			uint8_t rtcpre);
	STM32FXXX_RCC_PLL *pll;
	STM32FXXX_RCC_PLL_I2S *pll_i2s;
	STM32FXXX_RCC_PLL_SAI *pll_sai;
	void (*inic)(void);
	void (*henable)(uint8_t hclock);
	void (*hselect)(uint8_t sysclk);
	void (*lenable)(uint8_t lclock);
	void (*lselect)(uint8_t lclock);
} STM32FXXX_RCC_HANDLER;

STM32FXXX_RCC_HANDLER* rcc(void);

/*** Procedure & Function Headers ***/
void STM32FXXX_PLL_Division(uint8_t pllm, uint16_t plln, uint8_t pllp,
		uint8_t pllq);
void STM32FXXX_Rcc_PLL_CLK_Enable(void);
void STM32FXXX_Rcc_PLL_I2S_Enable(void);
void STM32FXXX_Rcc_PLL_SAI_Enable(void);
void rcc_start(void);
void STM32FXXX_Rcc_HEnable(uint8_t hclock);
void STM32FXXX_Rcc_HSelect(uint8_t hclock);
void STM32FXXX_Rcc_LEnable(uint8_t lclock);
void STM32FXXX_Rcc_LSelect(uint8_t lclock);
void STM32FXXX_Prescaler(uint16_t ahbpre, uint8_t ppre1, uint8_t ppre2,
		uint8_t rtcpre);

#endif
/*** EOF ***/

