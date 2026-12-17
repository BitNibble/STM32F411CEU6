/******************************************************************************
	STM32 XXX TIM 9 to 14
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-XXX
Date:     22062023
*******************************************************************************/
#ifndef _STM32FXXXTIM9TO14_H_
	#define _STM32FXXXTIM9TO14_H_

/*** Library ***/
#include "stm32f411ceu6.h"
/*** TIMER 9 TO 14 TypeDef***/
// ( 9/12 ) TIM
typedef const struct
{
	void (*start)(void);
	void (*stop)(void);
}STM32FXXX_TIM9_Handler, STM32FXXX_TIM12_Handler;
// ( 10/11/13/14 ) TIM
typedef const struct
{
	void (*start)(void);
	void (*stop)(void);
}STM32FXXX_TIM10_Handler, STM32FXXX_TIM11_Handler, STM32FXXX_TIM13_Handler, STM32FXXX_TIM14_Handler;

STM32FXXX_TIM9_Handler* tim9(void);
STM32FXXX_TIM10_Handler* tim10(void);
STM32FXXX_TIM11_Handler* tim11(void);
STM32FXXX_TIM12_Handler* tim12(void);
STM32FXXX_TIM13_Handler* tim13(void);
STM32FXXX_TIM14_Handler* tim14(void);

#endif

/*** EOF ***/



