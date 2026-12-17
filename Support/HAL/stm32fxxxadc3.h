/******************************************************************************
	STM32 XXX ADC3
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-XXX
Date:     28022024
Comment:
	
*******************************************************************************/
#ifndef _STM32FXXXADC3_H_
	#define _STM32FXXXADC3_H_

/*** Library ***/
#include "stm32f411ceu6.h"
// ADC -> ADC3
typedef const struct
{
	void (*start)(void);
	void (*stop)(void);

}STM32FXXX_ADC3_Handler;

// INIC
STM32FXXX_ADC3_Handler* adc3(void);

#endif
/*** EOF ***/

