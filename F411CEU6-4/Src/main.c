/******************************************************************************
Title:    Simple RTC Clock with ST7789 & HC-05 Bluetooth
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32F411CEU6
******************************************************************************/
#include "st7789.h"
#include "armfunction.h"
#include "explode.h"

#include <stdio.h>
#include <stm32f411_adc1.h>
#include <stm32f411_rcc.h>
#include <stm32f411_rtc.h>
#include <stm32f411_systick.h>
#include <stm32f411_usart1.h>
#include <string.h>

/*** Configuration Constants ***/
#define BG_COLOUR           0x0000
#define ADC_DELAY_LOOPS     16U
#define ADC_SAMPLES         128U

#define BTN_DEBOUNCE_MS     25U
#define BTN_STEP_MS         700U
#define BTN_ENTER_MENU_MS   800U
#define BTN_LOCKOUT_MS      150U

/*** Menu States ***/
typedef enum {
    MENU_BLE = 0,
    MENU_HOUR,
    MENU_MINUTE,
    MENU_SECOND,
    MENU_YEAR,
    MENU_MONTH,
    MENU_WEEKDAY,
    MENU_DAY,
    MENU_CLOCK,
    MENU_COUNT
} MenuState_t;

static const char *const MENU_LABELS[MENU_COUNT] = {
    "BLE", "Set Hour", "Set Minute", "Set Second",
    "Set Year", "Set Month", "Set WeekDay", "Set Day", "Clock"
};

/*** Button State Machine Context ***/
typedef struct {
    uint8_t  stable;
    uint8_t  last_raw;
    uint8_t  ignore_next_lh;
    uint32_t debounce_ms;
    uint32_t hold_start_ms;
    uint32_t lockout_until_ms;
} ButtonFSM_t;

/*** Module State ***/
static ST7789_Handle lcd1;
static char bt_oneshot[32] = {0};
static char bt_rx[32]      = {0};
static char str[32]        = {0};

const char* WeekDay_String(uint8_t day);

/*** Function Prototypes ***/
static void Board_Init(void);
static void Increment_Menu_Setting(MenuState_t menu);
static void Process_Bluetooth(void);
static uint8_t Process_Button_Menu(ButtonFSM_t *btn, MenuState_t *menu, uint32_t now);
static void Process_Temperature(MenuState_t menu);
static void Render_Display(MenuState_t menu);

/******************************************************************************/
int main(void)
{
    Board_Init();

    EXPLODE_Handle seconds = EXPLODE_enable();
    MenuState_t menu        = MENU_CLOCK;
    ButtonFSM_t btn         = { .stable = 1U, .last_raw = 1U };
    uint8_t refresh_now     = 1U;
    char vecT[8]            = {0};

    while (1)
    {
        uint32_t now = millis();

        Process_Bluetooth();

        if (Process_Button_Menu(&btn, &menu, now)) {
            refresh_now = 1U;
        }

        Process_Temperature(menu);

        rtc()->tr2vec(vecT);
        uint8_t sec_tick = seconds.update(&seconds.par, vecT[5]);

        if (sec_tick || refresh_now) {
            if (sec_tick) {
                gpio()->toggle_hpin(dev()->gpio->c, (1U << 13));
            }
            Render_Display(menu);
            refresh_now = 0U;
        }
    }
}

/******************************************************************************/
static void Board_Init(void)
{
    rcc()->inic();
    fpu_enable();

    dev()->run->enable_peripheral(ADC1);
    dev()->run->enable_peripheral(GPIOA);
    dev()->run->enable_peripheral(GPIOB);
    dev()->run->enable_peripheral(GPIOC);

    /* PC13: User LED (Active-Low, start OFF) */
    gpio()->moder(GPIOC, MODE_OUTPUT, 13);
    dev()->gpio->c->BSRR = GPIO_BSRR_BS13;

    /* PA0: User Button K0 (Active-Low with Pull-Up) */
    gpio()->moder(GPIOA, MODE_INPUT, 0);
    gpio()->pupd(GPIOA, GPIO_PULLUP, 0);

    /* ST7789 LCD Boot Screen */
    lcd1 = st7789_enable(dev()->spi->spi1, 2, 3, 4, NULL);
    lcd1.run->start(&lcd1.par);
    lcd1.run->fill_screen(&lcd1.par, BG_COLOUR);
    lcd1.run->draw_circle(&lcd1.par, 210, 210, 15, ST77XX_CYAN);
    lcd1.run->draw_star5(&lcd1.par, 210, 210, 15, 5, ST77XX_GOLD);
    lcd1.run->stop(&lcd1.par);

    /* Peripherals */
    rtc()->inic();
    adc1()->temperature_setup();
    usart1()->inic();
}

/******************************************************************************/
static void Increment_Menu_Setting(MenuState_t menu)
{
    uint16_t val = 0;

    switch (menu)
    {
        case MENU_HOUR:    val = rtc()->get_hour();    rtc()->set_hour((val >= 23U) ? 0U : val + 1U);    break;
        case MENU_MINUTE:  val = rtc()->get_minute();  rtc()->set_minute((val >= 59U) ? 0U : val + 1U);  break;
        case MENU_SECOND:  val = rtc()->get_second();  rtc()->set_second((val >= 59U) ? 0U : val + 1U);  break;
        case MENU_YEAR:    val = rtc()->get_year();    rtc()->set_year((val >= 99U) ? 0U : val + 1U);    break;
        case MENU_MONTH:   val = rtc()->get_month();   rtc()->set_month((val >= 12U) ? 1U : val + 1U);   break;
        case MENU_WEEKDAY: val = rtc()->get_weekday(); rtc()->set_weekday((val >= 7U) ? 1U : val + 1U);  break;
        case MENU_DAY:     val = rtc()->get_day();     rtc()->set_day((val >= 31U) ? 1U : val + 1U);     break;
        default: break;
    }
}

/******************************************************************************/
static void Process_Bluetooth(void)
{
    usart1()->receive_string(bt_oneshot, bt_rx, sizeof(bt_rx), "\n");
    if (bt_oneshot[0] == '\0') {
        return;
    }

    size_t len = strlen(bt_oneshot);
    if (len > 0U && bt_oneshot[len - 1U] == '\r') {
        bt_oneshot[len - 1U] = '\0';
    }

    usart1()->transmit_string("Echo: ");
    usart1()->transmit_string(bt_oneshot);
    usart1()->transmit_string("\r\n");

    lcd1.run->start(&lcd1.par);
    lcd1.run->drawstring12x16_size(&lcd1.par, bt_oneshot, 10, 220, ST77XX_CYAN, BG_COLOUR, 16);
    lcd1.run->stop(&lcd1.par);
}

/******************************************************************************/
static uint8_t Process_Button_Menu(ButtonFSM_t *btn, MenuState_t *menu, uint32_t now)
{
    uint8_t changed = 0U;
    uint8_t raw     = (uint8_t)(dev()->gpio->a->IDR & 0x01U);

    if (raw != btn->last_raw) {
        btn->last_raw    = raw;
        btn->debounce_ms = now;
    }

    if ((now - btn->debounce_ms) >= BTN_DEBOUNCE_MS && raw != btn->stable)
    {
        btn->stable = raw;

        if (btn->stable == 0U) {
            /* HL: Button Pressed */
            btn->hold_start_ms  = now;
            btn->ignore_next_lh = 0U;
        } else {
            /* LH: Button Released */
            if (!btn->ignore_next_lh && (now >= btn->lockout_until_ms)) {
                if (*menu >= MENU_HOUR && *menu <= MENU_DAY) {
                    Increment_Menu_Setting(*menu);
                    changed = 1U;
                }
            }
            if (btn->ignore_next_lh) {
                btn->lockout_until_ms = now + BTN_LOCKOUT_MS;
            }
            btn->ignore_next_lh = 0U;
        }
    }

    /* LL: Held Grounded -> Step Menus */
    if (btn->stable == 0U) {
        uint32_t hold_threshold = (*menu == MENU_CLOCK) ? BTN_ENTER_MENU_MS : BTN_STEP_MS;
        if ((now - btn->hold_start_ms) >= hold_threshold) {
            *menu               = (MenuState_t)((*menu + 1U) % MENU_COUNT);
            btn->hold_start_ms  = now;
            btn->ignore_next_lh = 1U;
            changed             = 1U;
        }
    }

    return changed;
}

/******************************************************************************/
static void Process_Temperature(MenuState_t menu)
{
    static uint32_t adc_sum  = 0U;
    static uint8_t  delay    = ADC_DELAY_LOOPS;
    static uint8_t  samples  = ADC_SAMPLES;

    if (menu != MENU_CLOCK || --delay > 0U) {
        return;
    }

    delay = ADC_DELAY_LOOPS;

    if (samples > 0U) {
        samples--;
        adc_sum += adc1()->read_temperature();
        return;
    }

    samples = ADC_SAMPLES;
    uint16_t avg = (uint16_t)(adc_sum / ADC_SAMPLES);
    adc_sum = 0U;

    snprintf(str, sizeof(str), "%.1f C", exe()->calculate_temperature(avg));
    lcd1.run->start(&lcd1.par);
    lcd1.run->drawstring16x24_size(&lcd1.par, str, 130, 40, ST77XX_MAGENTA, BG_COLOUR, 8);
    lcd1.run->stop(&lcd1.par);
}

/******************************************************************************/
static void Render_Display(MenuState_t menu)
{
    char vecD[8] = {0};
    char vecT[8] = {0};

    rtc()->dr2vec(vecD);
    rtc()->tr2vec(vecT);

    lcd1.run->start(&lcd1.par);

    lcd1.run->drawstring16x24_size(&lcd1.par, (char *)MENU_LABELS[menu], 10, 10, ST77XX_BLUE, BG_COLOUR, 12);

    func()->format_string(str, sizeof(str), "%d%d-%d%d-20%d%d",
                          vecD[5], vecD[6], vecD[3], vecD[4], vecD[0], vecD[1]);
    lcd1.run->drawstring16x24(&lcd1.par, str, 10, 150, ST77XX_GREEN, BG_COLOUR);

    lcd1.run->drawstring12x16_size(&lcd1.par, (char *)WeekDay_String(vecD[2]), 10, 200, ST77XX_GREEN, BG_COLOUR, 7);

    func()->format_string(str, sizeof(str), "%d%d:%d%d:%d%d",
                          vecT[0], vecT[1], vecT[2], vecT[3], vecT[4], vecT[5]);
    lcd1.run->drawstring24x48_size(&lcd1.par, str, 15, 70, ST77XX_WHITE, BG_COLOUR, 8);

    lcd1.run->stop(&lcd1.par);
}

/*** EOF ***/

