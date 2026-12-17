/******************************************************************************
	STM32 XXX ADC2
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-XXX
Date:     28022024
Comment:
	
*******************************************************************************/
#ifndef _STM32FXXXADC2_H_
	#define _STM32FXXXADC2_H_

/*** Library ***/
#include "stm32f411ceu6.h"
// ADC -> ADC2
typedef const struct
{
	void (*start)(void);
	void (*stop)(void);
}STM32FXXX_ADC2_Handler;

// INIC
STM32FXXX_ADC2_Handler* adc2(void);

#endif
/*** EOF ***/

