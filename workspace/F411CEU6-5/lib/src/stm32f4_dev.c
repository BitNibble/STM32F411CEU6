/**********************************************************************
	stm32f4_dev.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32F411CEU6
**********************************************************************/
#include "stm32f4_dev.h"
#include <stdarg.h>
#include <math.h>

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
	.d = GPIOD,
	.e = GPIOE,
	.h = GPIOH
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

	.dma2         = DMA2,
	.dma2_stream0 = DMA2_Stream0,
	.dma2_stream1 = DMA2_Stream1,
	.dma2_stream2 = DMA2_Stream2,
	.dma2_stream3 = DMA2_Stream3,
	.dma2_stream4 = DMA2_Stream4,
	.dma2_stream5 = DMA2_Stream5,
	.dma2_stream6 = DMA2_Stream6,
	.dma2_stream7 = DMA2_Stream7
};

static DEV_tim tim_setup = {
	.tim1  = TIM1,
	.tim2  = TIM2,
	.tim3  = TIM3,
	.tim4  = TIM4,
	.tim5  = TIM5,
	.tim9  = TIM9,
	.tim10 = TIM10,
	.tim11 = TIM11
};

static DEV_usart usart_setup = {
	.usart1 = USART1,
	.usart2 = USART2,
	.usart6 = USART6
};

static DEV_spi spi_setup = {
	.spi1    = SPI1,
	.spi2    = SPI2,
	.spi3    = SPI3,
	.spi4    = SPI4,
	.spi5    = SPI5,
	.i2s2ext = I2S2ext,
	.i2s3ext = I2S3ext
};

static DEV_i2c i2c_setup = {
	.i2c1 = I2C1,
	.i2c2 = I2C2,
	.i2c3 = I2C3
};

static DEV_adc adc_setup = {
	.adc1        = ADC1,
	.adc1_common = ADC1_COMMON
};

static DEV_ext ext_setup = {
	.sdio                = SDIO,
	.usb_otg_global      = USB_OTG_FS,
	.usb_otg_device      = (USB_OTG_DeviceTypeDef *)      (USB_OTG_FS_PERIPH_BASE + USB_OTG_DEVICE_BASE),
	.usb_otg_inendpoint  = (USB_OTG_INEndpointTypeDef *)  (USB_OTG_FS_PERIPH_BASE + USB_OTG_IN_ENDPOINT_BASE),
	.usb_otg_outendpoint = (USB_OTG_OUTEndpointTypeDef *) (USB_OTG_FS_PERIPH_BASE + USB_OTG_OUT_ENDPOINT_BASE),
	.usb_otg_host        = (USB_OTG_HostTypeDef *)        (USB_OTG_FS_PERIPH_BASE + USB_OTG_HOST_BASE),
	.usb_otg_hostchannel = (USB_OTG_HostChannelTypeDef *) (USB_OTG_FS_PERIPH_BASE + USB_OTG_HOST_CHANNEL_BASE)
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
		case SYSCFG_BASE:            SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SYSCFGEN); break;
		case PWR_BASE:               SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_PWREN);    break;
		case CRC_BASE:               SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CRCEN);    break;
		case WWDG_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_WWDGEN);   break;
		/* GPIO Subsystems */
		case GPIOA_BASE:             SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOAEN);  break;
		case GPIOB_BASE:             SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOBEN);  break;
		case GPIOC_BASE:             SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOCEN);  break;
		case GPIOD_BASE:             SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIODEN);  break;
		case GPIOE_BASE:             SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOEEN);  break;
		case GPIOH_BASE:             SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOHEN);  break;
		/* DMA Engines */
		case DMA1_BASE:              SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA1EN);   break;
		case DMA2_BASE:              SET_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA2EN);   break;
		/* APB2 Timers */
		case TIM1_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM1EN);   break;
		case TIM9_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM9EN);   break;
		case TIM10_BASE:             SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM10EN);  break;
		case TIM11_BASE:             SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM11EN);  break;
		/* APB1 Timers */
		case TIM2_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM2EN);   break;
		case TIM3_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM3EN);   break;
		case TIM4_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM4EN);   break;
		case TIM5_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM5EN);   break;
		/* USART */
		case USART1_BASE:            SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART1EN); break;
		case USART2_BASE:            SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_USART2EN); break;
		case USART6_BASE:            SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART6EN); break;
		/* I2C */
		case I2C1_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C1EN);   break;
		case I2C2_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C2EN);   break;
		case I2C3_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C3EN);   break;
		/* SPI */
		case SPI1_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI1EN);   break;
		case SPI2_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI2EN);   break;
		case SPI3_BASE:              SET_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI3EN);   break;
		case SPI4_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI4EN);   break;
		case SPI5_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI5EN);   break;
		/* ADC & Connectivity */
		case ADC1_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_ADC1EN);   break;
		case SDIO_BASE:              SET_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SDIOEN);   break;
		case USB_OTG_FS_PERIPH_BASE: SET_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_OTGFSEN);  break;
		default:                     break;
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
case SYSCFG_BASE:            CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SYSCFGEN); break;
case PWR_BASE:               CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_PWREN);    break;
case CRC_BASE:               CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_CRCEN);    break;
case WWDG_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_WWDGEN);   break;
case GPIOA_BASE:             CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOAEN);  break;
case GPIOB_BASE:             CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOBEN);  break;
case GPIOC_BASE:             CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOCEN);  break;
case GPIOD_BASE:             CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIODEN);  break;
case GPIOE_BASE:             CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOEEN);  break;
case GPIOH_BASE:             CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_GPIOHEN);  break;
case DMA1_BASE:              CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA1EN);   break;
case DMA2_BASE:              CLEAR_BIT(core_setup.rcc->AHB1ENR, RCC_AHB1ENR_DMA2EN);   break;
case TIM1_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM1EN);   break;
case TIM9_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM9EN);   break;
case TIM10_BASE:             CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM10EN);  break;
case TIM11_BASE:             CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_TIM11EN);  break;
case TIM2_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM2EN);   break;
case TIM3_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM3EN);   break;
case TIM4_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM4EN);   break;
case TIM5_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_TIM5EN);   break;
case USART1_BASE:            CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART1EN); break;
case USART2_BASE:            CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_USART2EN); break;
case USART6_BASE:            CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_USART6EN); break;
case I2C1_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C1EN);   break;
case I2C2_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C2EN);   break;
case I2C3_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_I2C3EN);   break;
case SPI1_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI1EN);   break;
case SPI2_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI2EN);   break;
case SPI3_BASE:              CLEAR_BIT(core_setup.rcc->APB1ENR, RCC_APB1ENR_SPI3EN);   break;
case SPI4_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI4EN);   break;
case SPI5_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SPI5EN);   break;
case ADC1_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_ADC1EN);   break;
case SDIO_BASE:              CLEAR_BIT(core_setup.rcc->APB2ENR, RCC_APB2ENR_SDIOEN);   break;
case USB_OTG_FS_PERIPH_BASE: CLEAR_BIT(core_setup.rcc->AHB2ENR, RCC_AHB2ENR_OTGFSEN);  break;
default:                     break;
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
STM32_DEVICE* dev(void) { return &device; }

/*******************************************************************/
/************************* Generic UTILS ***************************/
/*******************************************************************/
U_word writeHLbyte(uint16_t v)
{
    U_word w;
    w.par.h = v >> 8;
    w.par.l = v & 0xFF;
    return w;
}

/************************** I2C UTILS ******************************/
void I2C_SclClock(I2C_TypeDef *i2c, uint32_t scl_hz)
{
	// --- Software reset ---
	exe()->write_field(&i2c->CR1, I2C_CR1_SWRST, I2C_CR1_SWRST_Pos,1);
	exe()->write_field(&i2c->CR1, I2C_CR1_SWRST, I2C_CR1_SWRST_Pos,0);

	// --- Get peripheral clock ---
	uint32_t pclk1     = dev()->get->pclk1();        // Hz
	uint32_t freq_mhz  = pclk1 / 1000000;    // MHz

	// --- CR2.FREQ (must be MHz) ---
	exe()->write_block(&i2c->CR2, 6, 0, (freq_mhz & 0x3F));

	// --- Standard or Fast mode ---
	uint32_t ccr = 0;

	if (scl_hz <= 100000) {
		// ---------- STANDARD MODE ----------
		CLEAR_BIT(i2c->CCR, I2C_CCR_FS);     // FS = 0 → standard mode

		ccr = pclk1 / (2 * scl_hz);
		if (ccr < 4) ccr = 4;

		exe()->write_block(&i2c->CCR, 12, 0, ccr);

		// TRISE = freq_mhz + 1
		exe()->write_block(&i2c->TRISE, 6, 0, freq_mhz + 1);

	} else {
		// ---------- FAST MODE ----------
		exe()->write_field(&i2c->CCR, I2C_CCR_FS, I2C_CCR_FS_Pos,1); // FS = 1 → fast mode

		// Duty = 0 → Tlow/Thigh = 2
		ccr = pclk1 / (3 * scl_hz);
		if (ccr < 1) ccr = 1;

		exe()->write_block(&i2c->CCR, 12, 0, ccr);

		// TRISE = freq_mhz * 300ns + 1
		uint32_t trise = ((freq_mhz * 300) / 1000) + 1;
		exe()->write_block(&i2c->TRISE, 6, 0, trise);
	}

	// --- Enable peripheral ---
	exe()->write_field(&i2c->CR1, I2C_CR1_PE, I2C_CR1_PE_Pos,1);
}

/**************************** ADC UTILS ****************************/
/* --- Regular sequence auto (0 < count <= 16) --- */
void adc_set_regular_auto(ADC_TypeDef *adc, ADC_RegularTracker *tracker, uint8_t count, ...)
{
    if (count == 0 || count > 16) return;

    va_list args;
    va_start(args, count);

    /* store tracker */
    tracker->length = count;
    tracker->index  = 0;

    /* clear SQR registers */
    adc->SQR1 &= ~ADC_SQR1_L;         /* clear L first */
    adc->SQR1 &= ~0x000FFFFFU;
    adc->SQR2 = 0;
    adc->SQR3 = 0;

    /* set length L = count - 1 */
    exe()->write_field(&adc->SQR1, ADC_SQR1_L, ADC_SQR1_L_Pos,(uint32_t)((count - 1) & 0x0F));

    for (uint8_t i = 0; i < count; ++i) {
        uint8_t ch = (uint8_t)va_arg(args, int);
        tracker->sequence[i] = ch;

        /* internal channels handling */
        if (ch == 16 || ch == 17) {
            exe()->write_field(&ADC->CCR, ADC_CCR_TSVREFE, ADC_CCR_TSVREFE_Pos,1);     /* enable temp + vref */
        } else if (ch == 18) {
            exe()->write_field(&ADC->CCR, ADC_CCR_VBATE, ADC_CCR_VBATE_Pos,1);       /* enable VBAT */
        }

        /* sampling time: 3 bits per channel.
           use long (7) for internal channels, default medium (3) for externals */
        uint32_t smp = (ch >= 16) ? 7U : 3U;
        if (ch <= 9) {
            /* SMPR2: SMP0..SMP9, pos = 3 * ch */
            exe()->write_block(&adc->SMPR2, 3, (uint8_t)(3 * ch), smp);
        } else {
            /* SMPR1: SMP10..SMP17, pos = 3 * (ch - 10) */
            exe()->write_block(&adc->SMPR1, 3, (uint8_t)(3 * (ch - 10)), smp);
        }

        /* write channel into SQRx: 5 bits per slot */
        uint8_t pos_bit;
        if (i < 6) {
            pos_bit = 5 * i;                 /* SQR3, SQ1..SQ6 */
            exe()->write_block(&adc->SQR3, 5, pos_bit, ch);
        } else if (i < 12) {
            pos_bit = 5 * (i - 6);           /* SQR2, SQ7..SQ12 */
            exe()->write_block(&adc->SQR2, 5, pos_bit, ch);
        } else {
            pos_bit = 5 * (i - 12);          /* SQR1, SQ13..SQ16 */
            exe()->write_block(&adc->SQR1, 5, pos_bit, ch);
        }
    }

    va_end(args);
}

/* --- Injected sequence auto (0 < count <= 4) --- */
void adc_set_injected_auto(ADC_TypeDef *adc, ADC_InjectTracker *tracker, uint8_t count, ...)
{
    if (count == 0 || count > 4) return;

    va_list args;
    va_start(args, count);

    tracker->length = count;
    tracker->index  = 0;

    /* clear JSQR */
    adc->JSQR = 0;

    /* set JL = count - 1 in JSQR */
    exe()->write_block(&adc->JSQR, 2, 20, (uint32_t)((count - 1) & 0x3)); /* JL is 2 bits at pos 20 */

    for (uint8_t i = 0; i < count; ++i) {
        uint8_t ch = (uint8_t)va_arg(args, int);
        tracker->sequence[i] = ch;

        /* internal channels handling */
        if (ch == 16 || ch == 17) {
            //exe()->write_field_value(&ADC->CCR, ADC_CCR_TSVREFE, 1);
            exe()->write_field(&dev()->adc->adc1_common->CCR, ADC_CCR_TSVREFE, ADC_CCR_TSVREFE_Pos,1);
        } else if (ch == 18) {
            //exe()->write_field_value(&ADC->CCR, ADC_CCR_VBATE, 1);
            exe()->write_field(&dev()->adc->adc1_common->CCR, ADC_CCR_VBATE, ADC_CCR_VBATE_Pos,1);
        }

        /* sampling time */
        uint32_t smp = (ch >= 16) ? 7U : 3U;
        if (ch <= 9) {
            exe()->write_block(&adc->SMPR2, 3, (uint8_t)(3 * ch), smp);
        } else {
            exe()->write_block(&adc->SMPR1, 3, (uint8_t)(3 * (ch - 10)), smp);
        }

        /* JSQR: JSQ4..JSQ1 fields are 5 bits each; hardware expects reversed order:
           position: JSQ1 is highest of those bits; easiest is to place at bit pos = 5*(3 - i) */
        uint8_t pos_bit = 5 * (3 - i);
        exe()->write_block(&adc->JSQR, 5, pos_bit, ch);
    }

    va_end(args);
}

/************************** USART UTILS ***************************/
void Usart_WordLength(USART_TypeDef* usart, uint8_t wordlength) {
    if(wordlength == 9) usart->CR1 |= (1 << USART_CR1_M_Pos);
    else usart->CR1 &= ~(1 << USART_CR1_M_Pos);
}

/*
void Usart_StopBits(USART_TypeDef* usart, double stopbits) {
    usart->CR2 &= ~USART_CR2_STOP;
    if(fabs(stopbits-0.5)<1e-6) usart->CR2 |= USART_CR2_STOP_0;
    else if(fabs(stopbits-1.5)<1e-6) usart->CR2 |= USART_CR2_STOP;
    else if(fabs(stopbits-2.0)<1e-6) usart->CR2 |= USART_CR2_STOP_1;
}
*/

void Usart_StopBits(USART_TypeDef* usart, USART_StopBits_t stop)
{
    usart->CR2 &= ~USART_CR2_STOP;
    usart->CR2 |= ((uint32_t)stop << USART_CR2_STOP_Pos);
}

void Usart_SamplingMode(USART_TypeDef* usart, uint8_t samplingmode, uint32_t baudrate) {
    if(samplingmode==8) usart->CR1 |= USART_CR1_OVER8;
    else { usart->CR1 &= ~USART_CR1_OVER8; samplingmode=16; }

    uint32_t pclk = (usart==USART1 || usart==USART6)? dev()->get->pclk2() : dev()->get->pclk1();
    double usartdiv = (double)pclk / (samplingmode * baudrate);
    uint32_t mantissa = (uint32_t)usartdiv;
    double fractionf = usartdiv - mantissa;
    uint32_t brr = 0;

    if(samplingmode==16) {
        uint32_t fraction = (uint32_t)round(fractionf*16);
        if(fraction==16){ mantissa++; fraction=0; }
        brr = (mantissa<<4) | (fraction & 0xF);
    } else {
        uint32_t fraction = (uint32_t)round(fractionf*8);
        if(fraction==8){ mantissa++; fraction=0; }
        brr = (mantissa<<4) | ((fraction & 0x7)<<1);
    }
    usart->BRR = brr;
}

/************************** FPU ENABLE *****************************/
void fpu_enable(void) {
    dev()->core->scb->CPACR |= (0xF << 20);
}

/*** EOF ***/

