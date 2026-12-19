 /****************************************************************
Title:    A simple Clock
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Software: STM32CubeIDE v1.16.0 Build: 21983_20240628_1741 (UTC)
Hardware: STM32F411CEU6
Date: 14062026
Comment:
	Button K0:
GPIO PA0 - Button
	LED D2:
GPIO PC13 - D2
	SPI LCD
PA7 - SDA
PA5 - SCL
PA4 - RST
PA3 - DC
PA2 - CS
3.3V - BL
****************************************************************/
#include "stm32fxxxrcc.h"
#include "arm_systick.h"
#include "stm32fxxxrtc.h"
#include "stm32fxxxadc1.h"
#include "stm32fxxxtim1and8.h"
#include "st7789.h"
/******/
#include "armfunction.h"
#include "explode.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stm32fxxxusart1.h"

char bt_oneshot[32] = {0};
char bt_rx[32]      = {0};


#define ADC_DELAY 16
#define ADC_SAMPLE 128
#define STEP_DELAY 100000
#define MAIN_MENU_DELAY 100000
#define BG_COLOUR 0x0000

char str[32];

const char* WeekDay_String(uint8_t day);

int main(void) {
    rcc()->inic();
    fpu_enable();
    rtc()->inic();

    char state[12];
    dev()->run->enable_peripheral(ADC1);
    dev()->run->enable_peripheral(GPIOA);
    dev()->run->enable_peripheral(GPIOB);
    dev()->run->enable_peripheral(GPIOC);

    EXPLODE_Handle PA = EXPLODE_enable();
    EXPLODE_Handle seconds = EXPLODE_enable();

    U_byte Menu;
    Menu.var = 8;

    U_dword adc_value;
    adc_value.var = 0;

    uint8_t count_1 = ADC_DELAY;
    uint8_t n_sample = ADC_SAMPLE;
    uint16_t incr_0 = 0;
    uint32_t skip_0 = 0;

    ST7789_Handle lcd1 = st7789_enable(dev()->spi->spi1, 2, 3, 4, NULL);

    //rtc()->inic();

    gpio()->moder(GPIOC, MODE_OUTPUT, 13);
    gpio()->moder(GPIOA, MODE_INPUT, 0);
    gpio()->pupd(GPIOA, GPIO_PULLUP, 0);

    adc1()->temperature_setup();

    char vecD[8]; // for calendar date
    char vecT[8]; // for calendar time

    dev()->gpio->c->BSRR = GPIO_BSRR_BS13; // Restored BSRR casing
    lcd1.run->start(&lcd1.par);
    lcd1.run->fill_screen(&lcd1.par, BG_COLOUR);
    lcd1.run->draw_circle(&lcd1.par, 210, 210, 15, ST77XX_CYAN);
    lcd1.run->draw_star5(&lcd1.par, 210, 210, 15, 5, ST77XX_GOLD);
    lcd1.run->stop(&lcd1.par);

    usart1()->inic();
    //usart1()->samplingmode(0, 9600); // Comment out if your HC-05 is configured for 38400
    //usart1()->transmit_string("STM32F411 Ready\r\n");


    while (1) {
        /* Poll for newline-terminated string from HC-05*/
        usart1()->receive_string(bt_oneshot, bt_rx, sizeof(bt_rx), "\n");
        if (bt_oneshot[0] != '\0') {
            // Strip optional '\r' if terminal sends CRLF
            size_t len = strlen(bt_oneshot);
            if (len > 0 && bt_oneshot[len - 1] == '\r') {
                bt_oneshot[len - 1] = '\0';
            }

            // Echo back to Bluetooth terminal
            usart1()->transmit_string("Echo: ");
            usart1()->transmit_string(bt_oneshot);
            usart1()->transmit_string("\r\n");

            // Display received text on ST7789 (below weekday at y = 220)
            lcd1.run->start(&lcd1.par);
            lcd1.run->drawstring12x16_size(&lcd1.par, bt_oneshot, 10, 220, ST77XX_CYAN, BG_COLOUR, 16);
            lcd1.run->stop(&lcd1.par);
        }
        /***/

        PA.update(&PA.par, dev()->gpio->a->IDR);
        switch (Menu.var) {
            case 0:
                strcpy(state, "ble");
                if (PA.par.LH & 1) {
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 1;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 1:
                strcpy(state, "set hour");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_hour();
                        incr_0 = (incr_0 > 22) ? 0 : incr_0 + 1;
                        rtc()->set_hour(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 2;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 2:
                strcpy(state, "Set Minute");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_minute();
                        incr_0 = (incr_0 > 58) ? 0 : incr_0 + 1;
                        rtc()->set_minute(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 3;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 3:
                strcpy(state, "Set Second");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_second();
                        incr_0 = (incr_0 > 58) ? 0 : incr_0 + 1;
                        rtc()->set_second(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 4;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 4:
                strcpy(state, "Set Year");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_year();
                        incr_0 = (incr_0 > 98) ? 0 : incr_0 + 1;
                        rtc()->set_year(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 5;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 5:
                strcpy(state, "Set Month");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_month();
                        incr_0 = (incr_0 > 11) ? 1 : incr_0 + 1;
                        rtc()->set_month(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 6;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 6:
                strcpy(state, "Set WeekDay");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_weekday();
                        incr_0 = (incr_0 > 6) ? 1 : incr_0 + 1;
                        rtc()->set_weekday(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 7;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 7:
                strcpy(state, "Set Day");
                if (PA.par.LH & 1) {
                    if (skip_0 > 0) {
                        incr_0 = rtc()->get_day();
                        incr_0 = (incr_0 > 30) ? 1 : incr_0 + 1;
                        rtc()->set_day(incr_0);
                    }
                    skip_0++;
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, STEP_DELAY, NULL, NULL)) {
                        Menu.var = 8;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;

            case 8:
                strcpy(state, "Clock");
                count_1--;
                if (!count_1) {
                    count_1 = ADC_DELAY;
                    if (n_sample) {
                        n_sample--;
                        adc_value.var += adc1()->read_temperature();
                    } else {
                        n_sample = ADC_SAMPLE;
                        adc_value.var /= ADC_SAMPLE;
                        snprintf(str, 8, "%.1f C", exe()->calculate_temperature(adc_value.var));
                        lcd1.run->start(&lcd1.par);
                        lcd1.run->drawstring16x24_size(&lcd1.par, str, 130, 40, ST77XX_MAGENTA, BG_COLOUR, 8);
                        lcd1.run->stop(&lcd1.par);
                        adc_value.var = 0;
                    }
                }
                if (PA.par.LH & 1) {
                    exe()->ftdelayReset(1);
                }
                if (PA.par.LL & 1) {
                    if (exe()->ftdelayCycles(1, MAIN_MENU_DELAY, NULL, NULL)) {
                        Menu.var = 0;
                        skip_0 = 0;
                        exe()->ftdelayReset(1);
                    }
                }
                break;
        }

        rtc()->dr2vec(vecD);
        rtc()->tr2vec(vecT);

        if (seconds.update(&seconds.par, vecT[5])) {
            gpio()->toggle_hpin(dev()->gpio->c, (1 << 13));

            lcd1.run->start(&lcd1.par);
            lcd1.run->drawstring16x24_size(&lcd1.par, state, 10, 10, ST77XX_BLUE, BG_COLOUR, 12);

            func()->format_string(str, 32, "%d%d-%d%d-20%d%d", vecD[5], vecD[6], vecD[3], vecD[4], vecD[0], vecD[1]);
            lcd1.run->drawstring16x24(&lcd1.par, str, 10, 150, ST77XX_GREEN, BG_COLOUR);

            lcd1.run->drawstring12x16_size(&lcd1.par, (char*)WeekDay_String(vecD[2]), 10, 200, ST77XX_GREEN, BG_COLOUR, 7);
            //lcd1.run->drawstring12x16_size(&lcd1.par, func()->ui32toa(dev()->get->pclk2()), 10, 200, ST77XX_GREEN, BG_COLOUR, 10);

            func()->format_string(str, 32, "%d%d:%d%d:%d%d", vecT[0], vecT[1], vecT[2], vecT[3], vecT[4], vecT[5]);
            lcd1.run->drawstring24x48_size(&lcd1.par, str, 15, 70, ST77XX_WHITE, BG_COLOUR, 8);
            //usart1()->transmit_string(str);
            lcd1.run->stop(&lcd1.par);
        }
    }
}

/*** EOF ***/
