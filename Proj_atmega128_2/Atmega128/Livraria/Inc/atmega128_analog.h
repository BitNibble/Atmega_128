/**********************************************************************
	ATMEGA128ANALOG (Interrupt-Driven Multi-Channel Oversampled ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega128 by ETT ET-BASE
Date:     21/12/2026
**********************************************************************/
#ifndef _ATMEGA128ANALOG_H_
	#define _ATMEGA128ANALOG_H_

/*** Library ***/
#include "atmega128.h"

/*** Constant & Macro ***/
#if !defined(__AVR_ATmega64__) && !defined(__AVR_ATmega128__)
	#error "Not Atmega 128"
#endif

// If using differential channels this value can be up to 32
#define MAX_CHANNEL       32
// 2^ADC_NUMBER_SAMPLE gives number of samples averaged (0 to 4)
#define ADC_NUMBER_SAMPLE 2
#define MUX_MASK          31

/*** Parameter ***/
typedef struct {
	uint8_t VREFF;
	uint8_t DIVISION_FACTOR;
} ADC0_Parameter;

/*** Handler ***/
typedef struct {
	ADC0_Parameter par;

	// V-table
	int (*read)(int selection);
	void (*disable)(void);
} ADC0_Handler;

void adc_enable(uint8_t Vreff, uint8_t Divfactor, uint8_t n_channel, ...);
ADC0_Handler* adc(void);

#endif
/*** EOF ***/

