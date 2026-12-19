/******************************************************************************
 STM32 FXXX RCC
 Author:   <sergio.salazar.santos@gmail.com>
 License:  GNU General Public License
 Hardware: STM32F411CEU6 / STM32F446RET6
 *******************************************************************************/
#include <stm32f411_rcc.h>
#include <stm32f411_systick.h>

/*** File Procedure & Function Headers ***/
static void RCC_Flash_SetLatency(uint32_t sysclk);
static void STM32FXXX_Rcc_Write_Enable(void);
static void STM32FXXX_Rcc_Write_Disable(void);
static uint8_t STM32FXXX_Rcc_PLL_Select(uint8_t hclock);

/*******   0 -> HSI    1 -> HSE   *********/
#ifndef H_Clock_Source
	#define H_Clock_Source 1
#endif
/****   PLL ON -> 1    PLL OFF = 0   ****/
#ifndef PLL_ON_OFF
	#define PLL_ON_OFF 1
#endif

/*** RCC Procedure & Function Definition ***/
void rcc_start(void) {
#if defined(STM32F446xx)
	const uint16_t multiply = 336; // VCO = 1MHz * 336 = 336MHz -> /2 = 168MHz (USB=48MHz via Q=7)
	const uint8_t  divide   = 2;
	const uint8_t  pllq     = 7;
	STM32FXXX_Prescaler(1, 4, 2, 0); // APB1 = 42MHz (<=45MHz), APB2 = 84MHz (<=90MHz)
#else
	const uint16_t multiply = 192; // VCO = 1MHz * 192 = 192MHz -> /2 = 96MHz (USB=48MHz via Q=4)
	const uint8_t divide = 2;
	const uint8_t pllq = 4;
	STM32FXXX_Prescaler(1, 2, 1, 0); // APB1 = 48MHz (<=50MHz), APB2 = 96MHz (<=100MHz)
#endif

	// 1. Enable selected high-speed clock source (falls back to HSI if HSE times out)
	STM32FXXX_Rcc_HEnable(H_Clock_Source);

	// 2. Select actual active source for PLL
	uint8_t active_src =
			(dev()->core->rcc->CR & RCC_CR_HSERDY) ? RCC_CLK_HSE : RCC_CLK_HSI;
	STM32FXXX_Rcc_PLL_Select(active_src);

	// 3. Derive PLLM for 1 MHz VCO input
	uint32_t input = dev()->get->pll_source();
	uint32_t pllm = input / 1000000UL;
	if (pllm < 2U)
		pllm = 2U;
	if (pllm > 63U)
		pllm = 63U;

	STM32FXXX_PLL_Division((uint8_t) pllm, multiply, divide, pllq);

	if (PLL_ON_OFF) {
		uint32_t sysclk = ((input / pllm) * multiply) / divide;

		// Set Flash latency & caches BEFORE switching SYSCLK to high-speed PLL
		RCC_Flash_SetLatency(sysclk);

		STM32FXXX_Rcc_PLL_CLK_Enable();
		STM32FXXX_Rcc_HSelect(RCC_HCLK_PLL);
	} else {
		RCC_Flash_SetLatency(input);
		STM32FXXX_Rcc_HSelect(active_src);
	}

	systick_configure();
}

static void RCC_Flash_SetLatency(uint32_t sysclk) {
	uint32_t ws;

	if (sysclk <= 30000000UL)
		ws = 0U;
	else if (sysclk <= 60000000UL)
		ws = 1U;
	else if (sysclk <= 90000000UL)
		ws = 2U;
	else if (sysclk <= 120000000UL)
		ws = 3U;
	else if (sysclk <= 150000000UL)
		ws = 4U;
	else
		ws = 5U;

	dev()->core->flash->ACR = (dev()->core->flash->ACR & ~FLASH_ACR_LATENCY_Msk)
			| ws;
	dev()->core->flash->ACR |= (FLASH_ACR_PRFTEN | FLASH_ACR_ICEN
			| FLASH_ACR_DCEN);
}

void STM32FXXX_Rcc_HEnable(uint8_t hclock) {
	uint8_t set = 1U;
	uint8_t rdy = 1U;
	uint32_t timeout = 0U;
	uint8_t choice = hclock;

	while (rdy) {
		switch (choice) {
		case RCC_CLK_HSI:
			if (set) {
				SET_BIT(dev()->core->rcc->CR, RCC_CR_HSION);
				timeout = 100000UL;
				set = 0U;
			} else if (dev()->core->rcc->CR & RCC_CR_HSIRDY) {
				rdy = 0U;
			} else if (--timeout == 0U) {
				rdy = 0U;
			}
			break;

		case RCC_CLK_HSE:
			if (set) {
				SET_BIT(dev()->core->rcc->CR, RCC_CR_HSEON);
				timeout = 200000UL; // ~50 ms timeout (prevents multi-second hang on dead crystal)
				set = 0U;
			} else if (dev()->core->rcc->CR & RCC_CR_HSERDY) {
				SET_BIT(dev()->core->rcc->CR, RCC_CR_CSSON); // Enable CSS only AFTER HSERDY
				rdy = 0U;
			} else if (--timeout == 0U) {
				CLEAR_BIT(dev()->core->rcc->CR, RCC_CR_HSEON);
				choice = RCC_CLK_HSI;
				set = 1U;
			}
			break;

		case RCC_CLK_HSEBYP:
			SET_BIT(dev()->core->rcc->CR, RCC_CR_HSEBYP);
			choice = RCC_CLK_HSE;
			break;

		default:
			choice = RCC_CLK_HSI;
			break;
		}
	}
}

void STM32FXXX_Rcc_HSelect(uint8_t hclock) {
	uint32_t timeout = 50000UL;
	uint8_t target = hclock;

	switch (hclock) {
	case RCC_HCLK_HSI:
		exe()->write_block(&dev()->core->rcc->CFGR, 2, RCC_CFGR_SW_Pos, 0U);
		break;
	case RCC_HCLK_HSE:
		exe()->write_block(&dev()->core->rcc->CFGR, 2, RCC_CFGR_SW_Pos, 1U);
		break;
	case RCC_HCLK_PLL:
		exe()->write_block(&dev()->core->rcc->CFGR, 2, RCC_CFGR_SW_Pos, 2U);
		break;
	case RCC_HCLK_PLLR:
#ifdef STM32F446xx
			exe()->write_block(&dev()->core->rcc->CFGR, 2, RCC_CFGR_SW_Pos, 3U);
		#else
		exe()->write_block(&dev()->core->rcc->CFGR, 2, RCC_CFGR_SW_Pos, 0U);
		target = RCC_HCLK_HSI;
#endif
		break;
	default:
		exe()->write_block(&dev()->core->rcc->CFGR, 2, RCC_CFGR_SW_Pos, 0U);
		target = RCC_HCLK_HSI;
		break;
	}

	while ((exe()->get_field(dev()->core->rcc->CFGR, RCC_CFGR_SWS_Msk,
			RCC_CFGR_SWS_Pos) != target) && --timeout)
		;
}

static uint8_t STM32FXXX_Rcc_PLL_Select(uint8_t hclock) {
	CLEAR_BIT(dev()->core->rcc->CR, RCC_CR_PLLON);
	while (dev()->core->rcc->CR & RCC_CR_PLLRDY)
		;

	CLEAR_BIT(dev()->core->rcc->CR, RCC_CR_PLLI2SON);
	while (dev()->core->rcc->CR & RCC_CR_PLLI2SRDY)
		;

	uint32_t src = (hclock == RCC_CLK_HSE) ? 1U : 0U;
	exe()->write_block(&dev()->core->rcc->PLLCFGR, 1, RCC_PLLCFGR_PLLSRC_Pos,
			src);
	return (uint8_t) exe()->get_block(dev()->core->rcc->PLLCFGR, 1,
			RCC_PLLCFGR_PLLSRC_Pos);
}

void STM32FXXX_Rcc_LEnable(uint8_t lclock) {
	uint8_t set = 1U;
	uint8_t rdy = 1U;
	uint32_t timeout = 0U;
	uint8_t choice = lclock;

	while (rdy) {
		switch (choice) {
		case RCC_CLK_LSI:
			if (set) {
				SET_BIT(dev()->core->rcc->CSR, RCC_CSR_LSION);
				timeout = 500000UL;
				set = 0U;
			} else if (dev()->core->rcc->CSR & RCC_CSR_LSIRDY) {
				rdy = 0U;
			} else if (--timeout == 0U) {
				rdy = 0U;
			}
			break;

		case RCC_CLK_LSE:
			if (set) {
				STM32FXXX_Rcc_Write_Enable();
				SET_BIT(dev()->core->rcc->BDCR, RCC_BDCR_LSEON);
				STM32FXXX_Rcc_Write_Disable();
				timeout = 1000000UL;
				set = 0U;
			} else if (dev()->core->rcc->BDCR & RCC_BDCR_LSERDY) {
				rdy = 0U;
			} else if (--timeout == 0U) {
				STM32FXXX_Rcc_Write_Enable();
				CLEAR_BIT(dev()->core->rcc->BDCR, RCC_BDCR_LSEON);
				STM32FXXX_Rcc_Write_Disable();
				choice = RCC_CLK_LSI;
				set = 1U;
			}
			break;

		case RCC_CLK_LSEBYP:
			STM32FXXX_Rcc_Write_Enable();
			SET_BIT(dev()->core->rcc->BDCR, RCC_BDCR_LSEBYP);
			STM32FXXX_Rcc_Write_Disable();
			choice = RCC_CLK_LSE;
			break;

		default:
			choice = RCC_CLK_LSI;
			break;
		}
	}
}

void STM32FXXX_Rcc_LSelect(uint8_t lclock) {
	uint32_t sel =
			(lclock == RTC_CLK_LSE) ? 1U : ((lclock == RTC_CLK_HSE) ? 3U : 2U);

	STM32FXXX_Rcc_Write_Enable();
	exe()->write_block(&dev()->core->rcc->BDCR, 2, RCC_BDCR_RTCSEL_Pos, sel);
	STM32FXXX_Rcc_Write_Disable();
}

void STM32FXXX_Prescaler(uint16_t ahbpre, uint8_t ppre1, uint8_t ppre2,
		uint8_t rtcpre) {
	uint32_t val_ppre2, val_ppre1, val_ahb;

	switch (ppre2) {
	case 2:
		val_ppre2 = 4U;
		break;
	case 4:
		val_ppre2 = 5U;
		break;
	case 8:
		val_ppre2 = 6U;
		break;
	case 16:
		val_ppre2 = 7U;
		break;
	default:
		val_ppre2 = 0U;
		break;
	}

	switch (ppre1) {
	case 2:
		val_ppre1 = 4U;
		break;
	case 4:
		val_ppre1 = 5U;
		break;
	case 8:
		val_ppre1 = 6U;
		break;
	case 16:
		val_ppre1 = 7U;
		break;
	default:
		val_ppre1 = 0U;
		break;
	}

	switch (ahbpre) {
	case 2:
		val_ahb = 8U;
		break;
	case 4:
		val_ahb = 9U;
		break;
	case 8:
		val_ahb = 10U;
		break;
	case 16:
		val_ahb = 11U;
		break;
	case 64:
		val_ahb = 12U;
		break;
	case 128:
		val_ahb = 13U;
		break;
	case 256:
		val_ahb = 14U;
		break;
	case 512:
		val_ahb = 15U;
		break;
	default:
		val_ahb = 0U;
		break;
	}

	exe()->write_block(&dev()->core->rcc->CFGR, 5, RCC_CFGR_RTCPRE_Pos, rtcpre);
	exe()->write_block(&dev()->core->rcc->CFGR, 3, RCC_CFGR_PPRE2_Pos,
			val_ppre2);
	exe()->write_block(&dev()->core->rcc->CFGR, 3, RCC_CFGR_PPRE1_Pos,
			val_ppre1);
	exe()->write_block(&dev()->core->rcc->CFGR, 4, RCC_CFGR_HPRE_Pos, val_ahb);
}

void STM32FXXX_PLL_Division(uint8_t pllm, uint16_t plln, uint8_t pllp,
		uint8_t pllq) {
	uint32_t val_pllp;

	CLEAR_BIT(dev()->core->rcc->CR, RCC_CR_PLLON);
	while (dev()->core->rcc->CR & RCC_CR_PLLRDY)
		;

	switch (pllp) {
	case 2:
		val_pllp = 0U;
		break;
	case 4:
		val_pllp = 1U;
		break;
	case 6:
		val_pllp = 2U;
		break;
	case 8:
		val_pllp = 3U;
		break;
	default:
		val_pllp = 0U;
		break;
	}

	exe()->write_block(&dev()->core->rcc->PLLCFGR, 4, RCC_PLLCFGR_PLLQ_Pos,
			pllq);
	exe()->write_block(&dev()->core->rcc->PLLCFGR, 2, RCC_PLLCFGR_PLLP_Pos,
			val_pllp);
	exe()->write_block(&dev()->core->rcc->PLLCFGR, 9, RCC_PLLCFGR_PLLN_Pos,
			plln);
	exe()->write_block(&dev()->core->rcc->PLLCFGR, 6, RCC_PLLCFGR_PLLM_Pos,
			pllm);
}

void STM32FXXX_Rcc_PLL_CLK_Enable(void) {
	volatile uint32_t rcc_time_out = 0xFFFFFFUL;
	SET_BIT(dev()->core->rcc->CR, RCC_CR_PLLON);
	while (!(dev()->core->rcc->CR & RCC_CR_PLLRDY) && --rcc_time_out)
		;
}

void STM32FXXX_Rcc_PLL_I2S_Enable(void) {
	volatile uint32_t rcc_time_out = 0xFFFFFFUL;
	SET_BIT(dev()->core->rcc->CR, RCC_CR_PLLI2SON);
	while (!(dev()->core->rcc->CR & RCC_CR_PLLI2SRDY) && --rcc_time_out)
		;
}

void STM32FXXX_Rcc_PLL_SAI_Enable(void) {
#ifdef RCC_CR_PLLSAION
	volatile uint32_t rcc_time_out = 0xFFFFFFUL;
	SET_BIT(dev()->core->rcc->CR, RCC_CR_PLLSAION);
	while (!(dev()->core->rcc->CR & RCC_CR_PLLSAIRDY) && --rcc_time_out);
#endif
}

static void STM32FXXX_Rcc_Write_Enable(void) {
	dev()->run->enable_peripheral(PWR);
	SET_BIT(dev()->core->pwr->CR, PWR_CR_DBP);
	while (!(dev()->core->pwr->CR & PWR_CR_DBP))
		;
}

static void STM32FXXX_Rcc_Write_Disable(void) {
	CLEAR_BIT(dev()->core->pwr->CR, PWR_CR_DBP);
}

/*** Handler Setup ***/
static STM32FXXX_RCC_PLL stm32fxxx_rcc_pll_setup = { .division =
		STM32FXXX_PLL_Division, .enable = STM32FXXX_Rcc_PLL_CLK_Enable };

static STM32FXXX_RCC_PLL_I2S stm32fxxx_rcc_pll_i2s_setup = { .enable =
		STM32FXXX_Rcc_PLL_I2S_Enable };

static STM32FXXX_RCC_PLL_SAI stm32fxxx_rcc_pll_sai_setup = { .enable =
		STM32FXXX_Rcc_PLL_SAI_Enable };

static STM32FXXX_RCC_HANDLER stm32fxxx_rcc_setup = { .prescaler =
		STM32FXXX_Prescaler, .pll = &stm32fxxx_rcc_pll_setup, .pll_i2s =
		&stm32fxxx_rcc_pll_i2s_setup, .pll_sai = &stm32fxxx_rcc_pll_sai_setup,
		.inic = rcc_start, .henable = STM32FXXX_Rcc_HEnable, .hselect =
				STM32FXXX_Rcc_HSelect, .lenable = STM32FXXX_Rcc_LEnable,
		.lselect = STM32FXXX_Rcc_LSelect };
STM32FXXX_RCC_HANDLER* rcc(void) {
	return &stm32fxxx_rcc_setup;
}

/*** EOF ***/

