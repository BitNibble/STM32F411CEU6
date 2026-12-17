/**********************************************************************
stm32f4_dev.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32F4 Family
**********************************************************************/
#include "stm32f4_dev.h"

/*** Hardware Peripheral Blocks (Flash-resident) ***/
static DEV_core core_setup = {
	.nvic      = NVIC,
	.scb       = SCB,
	.scnscb    = SCnSCB,
	.systick   = SysTick,
	.dwt       = DWT,
	.itm       = ITM,
	.tpi       = TPI,
	.mpu       = MPU,
	.fpu       = FPU,
	.coredebug = CoreDebug,
	.rcc       = RCC,
	.flash     = FLASH,
	.pwr       = PWR,
	.syscfg    = SYSCFG,
	.exti      = EXTI,
	.crc       = CRC,
	.iwdg      = IWDG,
	.wwdg      = WWDG,
	.dbgmcu    = DBGMCU,
	.rtc       = RTC
};

static DEV_gpio gpio_setup = {
	.a = GPIOA,
	.b = GPIOB,
	.c = GPIOC,
	#ifdef GPIOD
	.d = GPIOD,
	#endif
	#ifdef GPIOE
	.e = GPIOE,
	#endif
	#ifdef GPIOF
	.f = GPIOF,
	#endif
	#ifdef GPIOG
	.g = GPIOG,
	#endif
	#ifdef GPIOH
	.h = GPIOH,
	#endif
};

static DEV_dma dma_setup = {
	.dma1         = DMA1,
	.dma1_stream0 = DMA1_Stream0,
	.dma1_stream1 = DMA1_Stream1,
	.dma1_stream2 = DMA1_Stream2,
	.dma1_stream3 = DMA1_Stream3,
	.dma1_stream4 = DMA1_Stream4,
	.dma1_stream5 = DMA1_Stream5,
	.dma1_stream6 = DMA1_Stream6,
	.dma1_stream7 = DMA1_Stream7,

	#ifdef DMA2
	.dma2         = DMA2,
	.dma2_stream0 = DMA2_Stream0,
	.dma2_stream1 = DMA2_Stream1,
	.dma2_stream2 = DMA2_Stream2,
	.dma2_stream3 = DMA2_Stream3,
	.dma2_stream4 = DMA2_Stream4,
	.dma2_stream5 = DMA2_Stream5,
	.dma2_stream6 = DMA2_Stream6,
	.dma2_stream7 = DMA2_Stream7,
	#endif
};

static DEV_tim tim_setup = {
	.tim1  = TIM1,
	#ifdef TIM8
	.tim8  = TIM8,
	#endif
	.tim2  = TIM2,
	.tim3  = TIM3,
	.tim4  = TIM4,
	.tim5  = TIM5,
	#ifdef TIM9
	.tim9  = TIM9,
	#endif
	#ifdef TIM10
	.tim10 = TIM10,
	#endif
	#ifdef TIM11
	.tim11 = TIM11,
	#endif
};

static DEV_usart usart_setup = {
	.usart1 = USART1,
	.usart2 = USART2,
	#ifdef USART3
	.usart3 = USART3,
	#endif
	#ifdef UART4
	.uart4  = UART4,
	#endif
	#ifdef UART5
	.uart5  = UART5,
	#endif
	#ifdef USART6
	.usart6 = USART6,
	#endif
};

static DEV_spi spi_setup = {
	.spi1    = SPI1,
	.spi2    = SPI2,
	.spi3    = SPI3,
	#ifdef SPI4
	.spi4    = SPI4,
	#endif
	#ifdef SPI5
	.spi5    = SPI5,
	#endif
	#ifdef I2S2ext
	.i2s2ext = I2S2ext,
	#endif
	#ifdef I2S3ext
	.i2s3ext = I2S3ext,
	#endif
};

static DEV_i2c i2c_setup = {
	.i2c1 = I2C1,
	.i2c2 = I2C2,
	.i2c3 = I2C3,
};

static DEV_adc adc_setup = {
	.adc1        = ADC1,
	#ifdef ADC2
	.adc2        = ADC2,
	#endif
	#ifdef ADC3
	.adc3        = ADC3,
	#endif
	.adc1_common = ADC1_COMMON,
};

static DEV_ext ext_setup = {
	#ifdef SDIO
	.sdio                = SDIO,
	#endif
	#ifdef USB_OTG_FS
	.usb_otg_global      = USB_OTG_FS,
	.usb_otg_device      = USB_OTG_DEVICE,
	.usb_otg_inendpoint  = USB_OTG_IN_ENDPOINT,
	.usb_otg_outendpoint = USB_OTG_OUT_ENDPOINT,
	.usb_otg_host        = USB_OTG_HOST,
	.usb_otg_hostchannel = USB_OTG_HOST_CHANNEL,
	#endif
};

/*** Clock Tree Inspection ***/
static inline uint32_t get_pll_source(void)
{
	uint32_t src = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLSRC_Msk, RCC_PLLCFGR_PLLSRC_Pos);
	return src ? HSE_VALUE : HSI_VALUE;
}

static inline uint8_t get_pllm(void)
{
	return (uint8_t)exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLM_Msk, RCC_PLLCFGR_PLLM_Pos);
}

static inline uint16_t get_plln(void)
{
	return (uint16_t)exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, RCC_PLLCFGR_PLLN_Pos);
}

static inline uint8_t get_pllp(void)
{
	uint32_t p = exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLP_Msk, RCC_PLLCFGR_PLLP_Pos);
	return (uint8_t)((p + 1U) * 2U);
}

static inline uint8_t get_pllq(void)
{
	return (uint8_t)exe()->get_field(core_setup.rcc->PLLCFGR, RCC_PLLCFGR_PLLQ_Msk, RCC_PLLCFGR_PLLQ_Pos);
}

static inline uint32_t get_pll_vco_in(void)
{
	uint32_t m = get_pllm();
	if (m == 0U) return 0;
	return get_pll_source() / m;
}

static inline uint32_t get_pll_vco_out(void)
{
	return get_pll_vco_in() * get_plln();
}

static inline uint32_t get_pllclk(void)
{
	uint32_t divisor = get_pllp();
	if (divisor == 0U) return 0;
	return get_pll_vco_out() / divisor;
}

static inline uint32_t get_sysclk(void)
{
	uint32_t sws = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_SWS_Msk, RCC_CFGR_SWS_Pos);
	switch (sws)
	{
		case 0:  return HSI_VALUE;
		case 1:  return HSE_VALUE;
		case 2:  return get_pllclk();
		default: return HSI_VALUE;
	}
}

static inline uint32_t get_hclk(void)
{
	static const uint16_t ahb_presc_table[16] =
	{
		1, 1, 1, 1, 1, 1, 1, 1,
		2, 4, 8, 16, 64, 128, 256, 512
	};
	uint32_t hpre = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_HPRE_Msk, RCC_CFGR_HPRE_Pos);
	return get_sysclk() / ahb_presc_table[hpre & 0x0FU];
}

static uint8_t get_systickpre(void)
{
	uint32_t value = exe()->get_field(core_setup.systick->CTRL, SysTick_CTRL_CLKSOURCE_Msk, SysTick_CTRL_CLKSOURCE_Pos);
	return value ? 1U : 8U;
}

static uint32_t get_systickclk(void)
{
	return get_hclk() / get_systickpre();
}

static inline uint32_t get_pclk1(void)
{
	static const uint8_t apb_presc[8] = {1, 1, 1, 1, 2, 4, 8, 16};
	uint32_t ppre1 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE1_Msk, RCC_CFGR_PPRE1_Pos);
	return get_hclk() / apb_presc[ppre1 & 0x07U];
}

static inline uint32_t get_pclk2(void)
{
	static const uint8_t apb_presc[8] = {1, 1, 1, 1, 2, 4, 8, 16};
	uint32_t ppre2 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE2_Msk, RCC_CFGR_PPRE2_Pos);
	return get_hclk() / apb_presc[ppre2 & 0x07U];
}

static inline uint32_t get_timclk1(void)
{
	uint32_t ppre1 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE1_Msk, RCC_CFGR_PPRE1_Pos);
	uint32_t pclk1 = get_pclk1();
	uint32_t apb_div = ((ppre1 & 0x04U) == 0U) ? 1U : 2U;
	return pclk1 * apb_div;
}

static inline uint32_t get_timclk2(void)
{
	uint32_t ppre2 = exe()->get_field(core_setup.rcc->CFGR, RCC_CFGR_PPRE2_Msk, RCC_CFGR_PPRE2_Pos);
	uint32_t pclk2 = get_pclk2();
	uint32_t apb_div = ((ppre2 & 0x04U) == 0U) ? 1U : 2U;
	return pclk2 * apb_div;
}

static uint32_t get_adc_clk(void)
{
	uint32_t adcpre = exe()->get_field(adc_setup.adc1_common->CCR, ADC_CCR_ADCPRE_Msk, ADC_CCR_ADCPRE_Pos);
	uint32_t div = (adcpre + 1U) * 2U;
	return get_pclk2() / div;
}

/*** Enable / Disable Services ***/
static void enable_dev_fpu(void)
{
	#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
	core_setup.scb->CPACR |= ((3UL << 10 * 2) | (3UL << 11 * 2));
	#endif
}

static void disable_dev_fpu(void)
{
	core_setup.scb->CPACR &= ~((3UL << 10 * 2) | (3UL << 11 * 2));
}

static void enable_dev_peripheral(const void *peripheral_base)
{
	if (peripheral_base == NULL) return;

	switch ((uint32_t)peripheral_base)
	{
		/* Core & System */
		case SYSCFG_BASE:       SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SYSCFGEN);   break;
		case PWR_BASE:          SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_PWREN);      break;
		case CRC_BASE:          SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CRCEN);      break;
		case WWDG_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_WWDGEN);     break;
		/* GPIO Subsystems */
		case GPIOA_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOAEN);    break;
		case GPIOB_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOBEN);    break;
		case GPIOC_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOCEN);    break;
		#ifdef GPIOD_BASE
		case GPIOD_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIODEN);    break;
		#endif
		#ifdef GPIOE_BASE
		case GPIOE_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOEEN);    break;
		#endif
		#ifdef GPIOH_BASE
		case GPIOH_BASE:        SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOHEN);    break;
		#endif
		/* DMA Engines */
		case DMA1_BASE:         SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA1EN);     break;
		case DMA2_BASE:         SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA2EN);     break;
		/* APB2 Timers */
		case TIM1_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM1EN);     break;
		#ifdef TIM9_BASE
		case TIM9_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM9EN);     break;
		#endif
		#ifdef TIM10_BASE
		case TIM10_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM10EN);    break;
		#endif
		#ifdef TIM11_BASE
		case TIM11_BASE:        SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM11EN);    break;
		#endif
		/* APB1 Timers */
		case TIM2_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM2EN);     break;
		case TIM3_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM3EN);     break;
		case TIM4_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM4EN);     break;
		case TIM5_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM5EN);     break;
		/* USART / UART */
		case USART1_BASE:       SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART1EN);   break;
		case USART2_BASE:       SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_USART2EN);   break;
		#ifdef USART6_BASE
		case USART6_BASE:       SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART6EN);   break;
		#endif
		/* I2C */
		case I2C1_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C1EN);     break;
		case I2C2_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C2EN);     break;
		case I2C3_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C3EN);     break;
		/* SPI */
		case SPI1_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI1EN);     break;
		case SPI2_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI2EN);     break;
		case SPI3_BASE:         SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI3EN);     break;
		#ifdef SPI4_BASE
		case SPI4_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI4EN);     break;
		#endif
		#ifdef SPI5_BASE
		case SPI5_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI5EN);     break;
		#endif
		/* ADC & Connectivity */
		case ADC1_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_ADC1EN);     break;
		#ifdef SDIO_BASE
		case SDIO_BASE:         SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SDIOEN);     break;
		#endif
		#ifdef USB_OTG_FS_PERIPH_BASE
		case USB_OTG_FS_PERIPH_BASE: SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_OTGFSEN); break;
		#endif
		default:                break;
	}
	__DSB();
	volatile uint32_t dummy = core_setup.rcc->APB1ENR;
	(void)dummy;
}
static void disable_dev_peripheral(const void *peripheral_base)
{
	if (peripheral_base == NULL) return;
	switch ((uint32_t)peripheral_base)
	{
		case SYSCFG_BASE:       CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SYSCFGEN); break;
		case PWR_BASE:          CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_PWREN);    break;
		case CRC_BASE:          CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CRCEN);    break;
		case WWDG_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_WWDGEN);   break;
		case GPIOA_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOAEN);  break;
		case GPIOB_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOBEN);  break;
		case GPIOC_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOCEN);  break;
		#ifdef GPIOD_BASE
		case GPIOD_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIODEN);  break;
		#endif
		#ifdef GPIOE_BASE
		case GPIOE_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOEEN);  break;
		#endif
		#ifdef GPIOH_BASE
		case GPIOH_BASE:        CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOHEN);  break;
		#endif
		case DMA1_BASE:         CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA1EN);   break;
		case DMA2_BASE:         CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA2EN);   break;
		case TIM1_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM1EN);   break;
		#ifdef TIM9_BASE
		case TIM9_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM9EN);   break;
		#endif
		#ifdef TIM10_BASE
		case TIM10_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM10EN);  break;
		#endif
		#ifdef TIM11_BASE
		case TIM11_BASE:        CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM11EN);  break;
		#endif
		case TIM2_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM2EN);   break;
		case TIM3_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM3EN);   break;
		case TIM4_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM4EN);   break;
		case TIM5_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM5EN);   break;
		case USART1_BASE:       CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART1EN); break;
		case USART2_BASE:       CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_USART2EN); break;
		#ifdef USART6_BASE
		case USART6_BASE:       CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART6EN); break;
		#endif
		case I2C1_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C1EN);   break;
		case I2C2_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C2EN);   break;
		case I2C3_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C3EN);   break;
		case SPI1_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI1EN);   break;
		case SPI2_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI2EN);   break;
		case SPI3_BASE:         CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI3EN);   break;
		#ifdef SPI4_BASE
		case SPI4_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI4EN);   break;
		#endif
		#ifdef SPI5_BASE
		case SPI5_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI5EN);   break;
		#endif
		case ADC1_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_ADC1EN);   break;
		#ifdef SDIO_BASE
		case SDIO_BASE:         CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SDIOEN);   break;
		#endif
		#ifdef USB_OTG_FS_PERIPH_BASE
		case USB_OTG_FS_PERIPH_BASE: CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_OTGFSEN); break;
		#endif
		default:                break;
	}
	__DSB();
}
/*** V-Tables ***/
static DEV_get get_setup = {
	.pll_source  = get_pll_source,
	.pllm        = get_pllm,
	.plln        = get_plln,
	.pllp        = get_pllp,
	.pllq        = get_pllq,
	.pll_vco_in  = get_pll_vco_in,
	.pll_vco_out = get_pll_vco_out,
	.pllclk      = get_pllclk,
	.sysclk      = get_sysclk,
	.hclk        = get_hclk,
	.systickclk  = get_systickclk,
	.pclk1       = get_pclk1,
	.pclk2       = get_pclk2,
	.timclk1     = get_timclk1,
	.timclk2     = get_timclk2,
	.adc_clk     = get_adc_clk
};
static DEV_run run_setup = {
	.enable_fpu         = enable_dev_fpu,
	.disable_fpu        = disable_dev_fpu,
	.enable_peripheral  = enable_dev_peripheral,
	.disable_peripheral = disable_dev_peripheral,
	.enable_irq         = __NVIC_EnableIRQ,
	.disable_irq        = __NVIC_DisableIRQ,
	.irq_setpriority    = __NVIC_SetPriority
};
/*** DEV HANDLER ***/
static STM32_DEVICE device = {
	.core  = &core_setup,
	.gpio  = &gpio_setup,
	.dma   = &dma_setup,
	.tim   = &tim_setup,
	.usart = &usart_setup,
	.spi   = &spi_setup,
	.i2c   = &i2c_setup,
	.adc   = &adc_setup,
	.ext   = &ext_setup,
	.get   = &get_setup,
	.run   = &run_setup
};
/*** DEV ACCESSOR FUNCTION */
STM32_DEVICE dev(void) { return &device; }

/*** EOF ***/

