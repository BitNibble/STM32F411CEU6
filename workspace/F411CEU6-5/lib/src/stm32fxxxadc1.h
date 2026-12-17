/******************************************************************************
	STM32 XXX ADC1
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32-XXX
Date:     28022024
Comment:
	
*******************************************************************************/
#ifndef _STM32FXXXADC1_H_
	#define _STM32FXXXADC1_H_

/*** Library ***/
#include "stm32f411ceu6.h"
// ADC -> ADC1
typedef const struct
{
	/*** Procedures ***/
	void (*start_conversion)(void);
	void (*wait_end_of_conversion)(void);
	/*** Other ***/
	void (*start)(void);
	void (*stop)(void);
	void (*temperature_setup)(void);
	uint16_t (*read_temperature)(void);

}STM32FXXX_ADC1_Handler;

// INIC
STM32FXXX_ADC1_Handler* adc1(void);

#endif

/******
1º Sequence
2º Scope
	- Library Scope
	- File Scope
	- Function Scope
	- Precedence Scope
3º Pointer and Variable
4º Casting
******/

/*** EOF ***/

