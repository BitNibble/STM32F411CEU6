/******************************************************************************
	STM32 XXX TIM 1 and 8
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-XXX
Date:     22062023
Comment:
	
*******************************************************************************/
#ifndef STM32FXXXTIM1AND8_H
	#define STM32FXXXTIM1AND8_H

/*** Library ***/
#include "stm32f411ceu6.h"
/*************************/
/*** TIMER1and8 TypeDef***/
/*************************/
typedef const struct
{
	void (*start)(void);
	void (*stop)(void);
}STM32FXXX_TIM1_Handler, STM32FXXX_TIM8_Handler;

STM32FXXX_TIM1_Handler* tim1(void);
STM32FXXX_TIM8_Handler* tim8(void);

#endif
/*** EOF ***/

