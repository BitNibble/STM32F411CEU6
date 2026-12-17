/******************************************************************************
STM32 FXXX RTC
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-FXXX
Date:     19062023
Comment:

*******************************************************************************/
/*** File Library ***/
#include "stm32fxxxrtc.h"

/*** Define and Macro ***/
#define MAX_BACKUP_REGISTERS 80
#define MAX_HOUR 23
#define MAX_MINUTE 59
#define MAX_SECOND 59
#define MAX_YEAR 99
#define MAX_MONTH 12
#define MIN_MONTH 1
#define MAX_WEEKDAY 7
#define MIN_WEEKDAY 1
#define MAX_DAY 31
#define MIN_DAY 1
#define RTC_INIT_TIMEOUT 10000U
#define LSE_WAIT_TIMEOUT 4000000UL
#define LSI_WAIT_TIMEOUT 1000000UL
#define RTCSEL_LSI    0x02U // LSI oscillator clock
#define RTCSEL_LSE    0x01U // LSE oscillator clock
#define RTCSEL_HSE    0x03U // HSE oscillator clock

#ifndef RTC_KEY1
#define RTC_KEY1 0xCAU
#endif
#ifndef RTC_KEY2
#define RTC_KEY2 0x53U
#endif

/*** File Procedure & Function Header ***/
void RTC_PWR_clock(uint8_t state);
void RTC_BkpSram_clock(uint8_t state);
void RTC_Write_enable(void);
void RTC_Write_disable(void);
void RTC_Reg_unlock(void);
void RTC_Reg_write(volatile uint32_t* rtc_reg, uint32_t value);
void RTC_Stop_read(void);
void RTC_Wait_read(void);
void RTC_Set_tr(uint32_t value);
void RTC_Set_dr(uint32_t value);
uint16_t RTC_Get_ss(void);
char _rtc_bcd2dec(char num);
char _rtc_dec2bcd(char num);
uint8_t RTC_L_enable(unsigned int lclock);
static void set_rtc_clock_source(uint8_t clock_source);
void RTC_L_select(uint8_t lclock);
static void RTC_Set_Prescaler(uint8_t active_clock);

/*** Procedure & Function Definition ***/
void RTC_Clock(uint8_t state) {
	RTC_Write_enable();

	if (state) {
		RCC->BDCR |= (1U << RCC_BDCR_RTCEN_Pos);  // Enable RTC clock
		} else {
		RCC->BDCR &= ~(1U << RCC_BDCR_RTCEN_Pos); // Disable RTC clock
	}

	RTC_Write_disable();
}

void RTC_NVIC(RTC_NVIC_config type) {
	switch(type) {
		case RTC_ENABLE_WAKEUP:
		dev()->run->enable_irq(RTC_WKUP_IRQn);
		break;
		case RTC_ENABLE_ALARM:
		dev()->run->enable_irq(RTC_Alarm_IRQn);
		break;
		case RTC_DISABLE_WAKEUP:
		dev()->run->disable_irq(RTC_WKUP_IRQn);
		break;
		case RTC_DISABLE_ALARM:
		dev()->run->disable_irq(RTC_Alarm_IRQn);
		break;
		default:
		break;
	}
}

void RTC_IRQ_enable(RTC_IRQ_config type)
{
	RTC_Write_enable();
	RTC_Reg_unlock();

	switch (type) {
		case RTC_IRQ_ALARM:
		RTC->CR |= RTC_CR_ALRAIE;
		break;
		case RTC_IRQ_WAKEUP:
		RTC->CR |= RTC_CR_WUTIE;
		break;
		case RTC_IRQ_TS:
		RTC->CR |= RTC_CR_TSIE;
		break;
		case RTC_IRQ_TAMPER:
		RTC->TAFCR |= RTC_TAFCR_TAMPIE;
		break;
	}

	RTC_Write_disable();
}

void RTC_IRQ_disable(RTC_IRQ_config type)
{
	RTC_Write_enable();
	RTC_Reg_unlock();

	switch (type) {
		case RTC_IRQ_ALARM:
		RTC->CR &= ~RTC_CR_ALRAIE;
		break;
		case RTC_IRQ_WAKEUP:
		RTC->CR &= ~RTC_CR_WUTIE;
		break;
		case RTC_IRQ_TS:
		RTC->CR &= ~RTC_CR_TSIE;
		break;
		case RTC_IRQ_TAMPER:
		RTC->TAFCR &= ~RTC_TAFCR_TAMPIE;
		break;
	}

	RTC_Write_disable();
}

void RTC_Inic(uint8_t clock)
{ // RM0390 pg657
	RTC_PWR_clock(1);
	RTC_BkpSram_clock(1);

	uint8_t active_clock = RTC_L_enable(clock);
	RTC_L_select(active_clock);
	RTC_Clock(1);
	RTC_Set_Prescaler(active_clock);

	RTC_Stop_read();
}

void RTC_Default(void)
{ // RM0390 pg657
	RTC_Inic(1);
}

void RTC_Bkp_write(uint8_t registerIndex, uint8_t data) {
	if (registerIndex >= MAX_BACKUP_REGISTERS) {
		return;
	}

	RTC_PWR_clock(1);
	RTC_BkpSram_clock(1);
	RTC_Write_enable();

	exe()->write_bit_block(&RTC->BKP0R, BYTE_BITS, (registerIndex * BYTE_BITS), data);

	RTC_Write_disable();
}

uint8_t RTC_Bkp_read(uint8_t registerIndex) {
	uint8_t value = 0;

	if (registerIndex < MAX_BACKUP_REGISTERS) {
		value = exe()->get_bit_block(&RTC->BKP0R, BYTE_BITS, (registerIndex * BYTE_BITS));
	}

	return value;
}

void RTC_Set_hour(uint8_t hour) {
	if (hour > MAX_HOUR) {
		return;
	}

	uint32_t Time = 0;
	uint8_t t, u;

	RTC_PWR_clock(1);

	t = _rtc_dec2bcd(hour / 10);
	u = _rtc_dec2bcd(hour % 10);

	RTC_Wait_read();

	Time = RTC->TR;
	Time &= ~(RTC_TR_HT | RTC_TR_HU);
	Time |= (uint32_t)((u << RTC_TR_HU_Pos) | (t << RTC_TR_HT_Pos));

	RTC_Set_tr(Time);
	RTC_PWR_clock(0);
}

void RTC_Set_minute(uint8_t minute) {
	if (minute > MAX_MINUTE) {
		return;
	}

	uint32_t Time;
	uint8_t t, u;

	RTC_PWR_clock(1);

	t = _rtc_dec2bcd(minute / 10);
	u = _rtc_dec2bcd(minute % 10);

	RTC_Wait_read();

	Time = RTC->TR;
	Time &= ~(RTC_TR_MNT | RTC_TR_MNU);
	Time |= (uint32_t)((u << RTC_TR_MNU_Pos) | (t << RTC_TR_MNT_Pos));

	RTC_Set_tr(Time);
	RTC_PWR_clock(0);
}

void RTC_Set_second(uint8_t second) {
	if (second > MAX_SECOND) {
		return;
	}

	uint32_t Time;
	uint8_t t, u;

	RTC_PWR_clock(1);

	t = _rtc_dec2bcd(second / 10);
	u = _rtc_dec2bcd(second % 10);

	RTC_Wait_read();

	Time = RTC->TR;
	Time &= ~(RTC_TR_ST | RTC_TR_SU);
	Time |= (uint32_t)((u << RTC_TR_SU_Pos) | (t << RTC_TR_ST_Pos));

	RTC_Set_tr(Time);
	RTC_PWR_clock(0);
}

void RTC_Set_year(uint8_t year) {
	if (year > MAX_YEAR) {
		return;
	}

	uint32_t Date;
	uint8_t t, u;

	RTC_PWR_clock(1);

	t = _rtc_dec2bcd(year / 10);
	u = _rtc_dec2bcd(year % 10);

	RTC_Wait_read();

	Date = RTC->DR;
	Date &= ~(RTC_DR_YT | RTC_DR_YU);
	Date |= (uint32_t)((u << RTC_DR_YU_Pos) | (t << RTC_DR_YT_Pos));

	RTC_Set_dr(Date);
	RTC_PWR_clock(0);
}

void RTC_Set_month(uint8_t month) {
	if (month < MIN_MONTH || month > MAX_MONTH) {
		return;
	}

	uint32_t Date;
	uint8_t t, u;

	RTC_PWR_clock(1);

	t = _rtc_dec2bcd(month / 10);
	u = _rtc_dec2bcd(month % 10);

	RTC_Wait_read();

	Date = RTC->DR;
	Date &= ~(RTC_DR_MT | RTC_DR_MU);
	Date |= (uint32_t)((u << RTC_DR_MU_Pos) | (t << RTC_DR_MT_Pos));

	RTC_Set_dr(Date);
	RTC_PWR_clock(0);
}

void RTC_WeekDay(uint8_t weekday) {
	if (weekday < MIN_WEEKDAY || weekday > MAX_WEEKDAY) {
		return;
	}

	uint32_t Date;
	uint8_t u;

	RTC_PWR_clock(1);

	u = _rtc_dec2bcd(weekday % 10);

	RTC_Wait_read();

	Date = RTC->DR;
	Date &= ~RTC_DR_WDU;
	Date |= (uint32_t)(u << RTC_DR_WDU_Pos);

	RTC_Set_dr(Date);
	RTC_PWR_clock(0);
}

void RTC_Set_day(uint8_t day) {
	if (day < MIN_DAY || day > MAX_DAY) {
		return;
	}

	uint32_t Date;
	uint8_t t, u;

	RTC_PWR_clock(1);

	t = _rtc_dec2bcd(day / 10);
	u = _rtc_dec2bcd(day % 10);

	RTC_Wait_read();

	Date = RTC->DR;
	Date &= ~(RTC_DR_DT | RTC_DR_DU);
	Date |= (uint32_t)((u << RTC_DR_DU_Pos) | (t << RTC_DR_DT_Pos));

	RTC_Set_dr(Date);
	RTC_PWR_clock(0);
}

void RTC_dr2vec(char* rtc_vect)
{
	uint32_t dr = RTC->DR;

	rtc_vect[0] = _rtc_bcd2dec((dr >> RTC_DR_YT_Pos) & 0x0F);
	rtc_vect[1] = _rtc_bcd2dec((dr >> RTC_DR_YU_Pos) & 0x0F);
	rtc_vect[2] = _rtc_bcd2dec((dr >> RTC_DR_WDU_Pos) & 0x07);
	rtc_vect[3] = _rtc_bcd2dec((dr >> RTC_DR_MT_Pos) & 0x01);
	rtc_vect[4] = _rtc_bcd2dec((dr >> RTC_DR_MU_Pos) & 0x0F);
	rtc_vect[5] = _rtc_bcd2dec((dr >> RTC_DR_DT_Pos) & 0x03);
	rtc_vect[6] = _rtc_bcd2dec(dr & RTC_DR_DU);
}

void RTC_tr2vec(char* rtc_vect)
{
	uint32_t tr = RTC->TR;

	rtc_vect[0] = _rtc_bcd2dec((tr >> RTC_TR_HT_Pos) & 0x03);
	rtc_vect[1] = _rtc_bcd2dec((tr >> RTC_TR_HU_Pos) & 0x0F);
	rtc_vect[2] = _rtc_bcd2dec((tr >> RTC_TR_MNT_Pos) & 0x07);
	rtc_vect[3] = _rtc_bcd2dec((tr >> RTC_TR_MNU_Pos) & 0x0F);
	rtc_vect[4] = _rtc_bcd2dec((tr >> RTC_TR_ST_Pos) & 0x07);
	rtc_vect[5] = _rtc_bcd2dec(tr & RTC_TR_SU);
}

uint8_t RTC_Get_year(void){
	RTC_Wait_read();
	uint32_t dr = RTC->DR;
	return _rtc_bcd2dec((dr >> 16) & 0x00FF);
}
uint8_t RTC_Get_month(void){
	RTC_Wait_read();
	uint32_t dr = RTC->DR;
	return _rtc_bcd2dec((dr >> 8) & 0x001F);
}
uint8_t RTC_Get_weekday(void){
	RTC_Wait_read();
	uint32_t dr = RTC->DR;
	return _rtc_bcd2dec((dr >> 13) & 0x0007);
}
uint8_t RTC_Get_day(void){
	RTC_Wait_read();
	uint32_t dr = RTC->DR;
	return _rtc_bcd2dec(dr & 0x003F);
}
uint16_t RTC_Get_ss(void)
{
	RTC_Wait_read();
	return RTC->SSR;
}

uint8_t RTC_Get_hour(void){
	RTC_Wait_read();
	uint32_t tr = RTC->TR;
	return _rtc_bcd2dec((tr >> 16) & 0x003F);
}
uint8_t RTC_Get_minute(void){
	RTC_Wait_read();
	uint32_t tr = RTC->TR;
	return _rtc_bcd2dec((tr >> 8) & 0x007F);
}
uint8_t RTC_Get_second(void){
	RTC_Wait_read();
	uint32_t tr = RTC->TR;
	return _rtc_bcd2dec(tr & 0x007F);
}

/*** AUX Procedure & Function Definition ***/
void RTC_PWR_clock(uint8_t state)
{
	exe()->write_block(&RCC->APB1ENR, 1, RCC_APB1ENR_PWREN_Pos, state);
}
void RTC_BkpSram_clock(uint8_t state)
{
	#ifdef RCC_AHB1ENR_BKPSRAMEN_Pos
	exe()->write_block(&RCC->AHB1ENR, 1, RCC_AHB1ENR_BKPSRAMEN_Pos, state);
	#endif
	exe()->write_block(&RCC->AHB1LPENR, 1, RCC_AHB1LPENR_SRAM1LPEN_Pos, state);
}
void RTC_Write_enable(void)
{
	PWR->CR |= (1U << PWR_CR_DBP_Pos);
}
void RTC_Write_disable(void)
{
	PWR->CR &= ~(1U << PWR_CR_DBP_Pos);
}
void RTC_Reg_unlock(void)
{
	RTC->WPR = RTC_KEY1;
	RTC->WPR = RTC_KEY2;
}
void RTC_Reg_write(volatile uint32_t* rtc_reg, uint32_t value) {
	if (rtc_reg == NULL) {
		return;
	}

	RTC->ISR |= (1U << RTC_ISR_INIT_Pos);

	volatile uint32_t rtc_time_out = RTC_INIT_TIMEOUT;
	while (!(RTC->ISR & (1U << RTC_ISR_INITF_Pos)) && rtc_time_out) {
		rtc_time_out--;
	}

	if (!rtc_time_out) {
		RTC->ISR &= ~(1U << RTC_ISR_INIT_Pos);
		return;
	}

	*rtc_reg = value;
	RTC->ISR &= ~(1U << RTC_ISR_INIT_Pos);
}
void RTC_Stop_read(void)
{
	RTC->ISR &= ~(1U << RTC_ISR_RSF_Pos);
}
void RTC_Wait_read(void)
{
	volatile uint32_t rtc_time_out;
	for(rtc_time_out = 300U; !(RTC->ISR & (1U << RTC_ISR_RSF_Pos)) && rtc_time_out; rtc_time_out--);
}
void RTC_Set_tr(uint32_t value)
{
	RTC_Write_enable();
	RTC_Reg_unlock();
	RTC_Reg_write(&RTC->TR, value);
	RTC_Write_disable();
}
void RTC_Set_dr(uint32_t value)
{
	RTC_Write_enable();
	RTC_Reg_unlock();
	RTC_Reg_write(&RTC->DR, value);
	RTC_Write_disable();
}
static void RTC_Set_Prescaler(uint8_t active_clock)
{
	uint32_t prediv_a = 127U;
	uint32_t prediv_s = (active_clock == 0U) ? 249U : 255U; // 32kHz LSI -> 250Hz, 32.768kHz LSE -> 256Hz
	uint32_t prer = (prediv_a << RTC_PRER_PREDIV_A_Pos) | (prediv_s << RTC_PRER_PREDIV_S_Pos);
	RTC_Write_enable();
	RTC_Reg_unlock();
	RTC_Reg_write(&RTC->PRER, prer);
	RTC_Write_disable();
}
/*** COMMON ***/
char _rtc_bcd2dec(char num)
{
	return ((num / 16 * 10) + (num % 16));
}
char _rtc_dec2bcd(char num)
{
	return ((num / 10 * 16) + (num % 10));
}
uint8_t RTC_L_enable(unsigned int lclock) {
	if (lclock > 2U) {
		lclock = 0U;
	}
	if (lclock == 2U) {
		RTC_Write_enable();
		RCC->BDCR |= RCC_BDCR_LSEBYP;
		RTC_Write_disable();
		lclock = 1U;
	}
	if (lclock == 1U) {
		RTC_Write_enable();
		RCC->BDCR |= RCC_BDCR_LSEON;
		RTC_Write_disable();
		volatile uint32_t timeout = LSE_WAIT_TIMEOUT;
		while (!(RCC->BDCR & RCC_BDCR_LSERDY) && timeout) {
			timeout--;
		}
		if (RCC->BDCR & RCC_BDCR_LSERDY) {
			return 1U; // LSE locked and ready
		}
		// LSE stalled/slow: turn off LSE and fall back to LSI
		RTC_Write_enable();
		RCC->BDCR &= ~RCC_BDCR_LSEON;
		RTC_Write_disable();
		lclock = 0U;
	}
	if (lclock == 0U) {
		RTC_Write_enable();
		RCC->CSR |= RCC_CSR_LSION;
		RTC_Write_disable();
		volatile uint32_t timeout = LSI_WAIT_TIMEOUT;
		while (!(RCC->CSR & RCC_CSR_LSIRDY) && timeout) {
			timeout--;
		}
	}
	return 0U; // LSI active
}
static void set_rtc_clock_source(uint8_t clock_source) {
	RTC_Write_enable();
	exe()->write_field(&RCC->BDCR, RCC_BDCR_RTCSEL_Msk, RCC_BDCR_RTCSEL_Pos, clock_source);
	RTC_Write_disable();
}
void RTC_L_select(uint8_t lclock) {
	uint32_t current_sel = exe()->get_field(RCC->BDCR, RCC_BDCR_RTCSEL_Msk, RCC_BDCR_RTCSEL_Pos);
	uint8_t target_sel = (lclock == 1U) ? RTCSEL_LSE : ((lclock == 3U) ? RTCSEL_HSE : RTCSEL_LSI);
	// RTCSEL in BDCR can only be changed if currently 0 (no clock) unless Backup Domain Reset occurs
	if (current_sel != 0U && current_sel != target_sel) {
		RTC_Write_enable();
		RCC->BDCR |= RCC_BDCR_BDRST;
		RCC->BDCR &= ~RCC_BDCR_BDRST;
		RTC_Write_disable();
		RTC_L_enable(lclock);
	}
	set_rtc_clock_source(target_sel);
}
/*** RTC Procedure & Function Definition ***/
static STM32FXXX_RTC_Handler stm32fxxx_rtc_setup = {
	.get_year = RTC_Get_year,
	.get_month = RTC_Get_month,
	.get_weekday = RTC_Get_weekday,
	.get_day = RTC_Get_day,
	.get_hour = RTC_Get_hour,
	.get_minute = RTC_Get_minute,
	.get_second = RTC_Get_second,
	.set_day = RTC_Set_day,
	.set_month = RTC_Set_month,
	.set_weekday = RTC_WeekDay,
	.set_year = RTC_Set_year,
	.set_hour = RTC_Set_hour,
	.set_minute = RTC_Set_minute,
	.set_second = RTC_Set_second,
	.dr2vec = RTC_dr2vec,
	.tr2vec = RTC_tr2vec,
	.bkp_write = RTC_Bkp_write,
	.bkp_read = RTC_Bkp_read,
	.get_ss = RTC_Get_ss,
	.inic = RTC_Default,
};
STM32FXXX_RTC_Handler* rtc(void){ return (STM32FXXX_RTC_Handler*) &stm32fxxx_rtc_setup; }
/*** General RTC Function Definitions */
const char WeekDay_String(uint8_t weekday_n) {
	const char weekdays[] = {
		"Domingo", // 0 (unused)
		"Domingo", // 1
		"Segunda", // 2
		"Terca",   // 3
		"Quarta",  // 4
		"Quinta",  // 5
		"Sexta",   // 6
		"Sabado"   // 7
	};
	if (weekday_n >= 1 && weekday_n <= 7) {
		return weekdays[weekday_n];
		} else {
		return weekdays[1];
	}
}

/*** EOF ***/

