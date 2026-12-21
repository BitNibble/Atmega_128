/**********************************************************************
	ATMEGA128ANALOG (Interrupt-Driven Multi-Channel Oversampled ADC)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega128 by ETT ET-BASE
Date:     21/12/2026
**********************************************************************/
/*** Library ***/
#include "atmega128analog.h"
#include "atmega128_irq.h"
#include <stdarg.h>

static volatile int ADC_VALUE[MAX_CHANNEL];
static volatile uint8_t ADC_CHANNEL_GAIN[MAX_CHANNEL];
static volatile uint8_t ADC_N_CHANNEL;
static volatile uint8_t ADC_SELECTOR;
static volatile uint16_t adc_sample;
static volatile uint8_t adc_n_sample;

/*** Procedure and Function declaration ***/
int ANALOG_read(int selection);
void ANALOG_disable(void);
static void adc_callback(void);

/*** Internal State ***/
static ADC0_Handler atmega128_adc = {
	// Parameter
	.par = {
		.VREFF           = 0,
		.DIVISION_FACTOR = 128
	},
	// V-table
	.read    = ANALOG_read,
	.disable = ANALOG_disable
};

/*** Handler ***/
void adc_enable(uint8_t Vreff, uint8_t Divfactor, uint8_t n_channel, ...)
{
	va_list list;

	if(n_channel == 0){
		ADC_N_CHANNEL = 1;
	} else if(n_channel > MAX_CHANNEL){
		ADC_N_CHANNEL = MAX_CHANNEL;
	} else {
		ADC_N_CHANNEL = n_channel;
	}

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		// Release Analog Comparator multiplexer override (SFIOR.ACME)
		dev()->misc->sfior.par.acme = 0;

		ADC_SELECTOR = 0;
		adc_n_sample = 0;
		adc_sample   = 0;

		// Voltage Reference (0 = AREF, 1 = AVcc, 3 = Internal 2.56V)
		dev()->adc->admux.par.refs = 0;
		switch(Vreff){
			case 0:
				atmega128_adc.par.VREFF = 0;
				break;
			case 1:
				dev()->adc->admux.par.refs = 1;
				atmega128_adc.par.VREFF = 1;
				break;
			case 3:
				dev()->adc->admux.par.refs = 3;
				atmega128_adc.par.VREFF = 3;
				break;
			default:
				dev()->adc->admux.par.refs = 1;
				atmega128_adc.par.VREFF = 1;
				break;
		}

		// Right-adjust 10-bit result
		dev()->adc->admux.par.adlar = 0;

		// Parse channel/gain list & set single-ended PF0..PF7 pins as high-Z inputs
		va_start(list, n_channel);
		for(uint8_t i = 0; i < ADC_N_CHANNEL; i++){
			uint8_t ch = (uint8_t)va_arg(list, int);
			ADC_CHANNEL_GAIN[i] = ch;
			ADC_VALUE[i] = 0;

			if(ch <= 7){
				dev()->gpiof->ddr.var  &= ~(1 << ch);
				dev()->gpiof->port.var &= ~(1 << ch);
			}
		}
		va_end(list);

		// Select initial MUX channel
		dev()->adc->admux.par.mux = ADC_CHANNEL_GAIN[0] & MUX_MASK;

		// Prescaler
		dev()->adc->adcsra.par.adps = 0;
		switch(Divfactor){
			case 2:
				dev()->adc->adcsra.par.adps = 1;
				atmega128_adc.par.DIVISION_FACTOR = 2;
				break;
			case 4:
				dev()->adc->adcsra.par.adps = 2;
				atmega128_adc.par.DIVISION_FACTOR = 4;
				break;
			case 8:
				dev()->adc->adcsra.par.adps = 3;
				atmega128_adc.par.DIVISION_FACTOR = 8;
				break;
			case 16:
				dev()->adc->adcsra.par.adps = 4;
				atmega128_adc.par.DIVISION_FACTOR = 16;
				break;
			case 32:
				dev()->adc->adcsra.par.adps = 5;
				atmega128_adc.par.DIVISION_FACTOR = 32;
				break;
			case 64:
				dev()->adc->adcsra.par.adps = 6;
				atmega128_adc.par.DIVISION_FACTOR = 64;
				break;
			case 128:
			default:
				dev()->adc->adcsra.par.adps = 7;
				atmega128_adc.par.DIVISION_FACTOR = 128;
				break;
		}

		// Register callback with central IRQ layer
		irq()->adc->complete = adc_callback;

		// Disable Free Running mode, enable ADC first, clear stale ADIF, enable IRQ, and start
		dev()->adc->adcsra.par.adfr = 0;
		dev()->adc->adcsra.par.aden = 1;
		dev()->adc->adcsra.par.adif = 1;
		dev()->adc->adcsra.par.adie = 1;
		dev()->adc->adcsra.par.adsc = 1;
	}

	dev()->cpu->sreg.var |= (1 << 7);
}

ADC0_Handler* adc(void){ return &atmega128_adc; }

/*** Procedure and Function definition ***/
int ANALOG_read(int selection)
{
	int val;

	if(selection < 0 || selection >= ADC_N_CHANNEL){
		return 0;
	}

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		val = ADC_VALUE[selection];
	}
	return val;
}

void ANALOG_disable(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		dev()->adc->adcsra.par.aden = 0;
		dev()->adc->adcsra.par.adie = 0;
		dev()->adc->adcsra.par.adif = 1;
		irq()->adc->complete = NULL;
	}
}

/*** Default Callback definition ***/
static void adc_callback(void)
{
	uint16_t adc_tmp = readHLbyte(dev()->adc->adc);

	adc_sample += adc_tmp;
	adc_n_sample++;

	if(adc_n_sample >= (1 << ADC_NUMBER_SAMPLE)){
		ADC_VALUE[ADC_SELECTOR] = (int)(adc_sample >> ADC_NUMBER_SAMPLE);
		adc_n_sample = 0;
		adc_sample   = 0;

		if((ADC_SELECTOR + 1) < ADC_N_CHANNEL){
			ADC_SELECTOR++;
		} else {
			ADC_SELECTOR = 0;
		}
		dev()->adc->admux.par.mux = ADC_CHANNEL_GAIN[ADC_SELECTOR] & MUX_MASK;
	}

	// Continuously retrigger next conversion in background
	dev()->adc->adcsra.par.adsc = 1;
}

/*** EOF ***/

