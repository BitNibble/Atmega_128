/********************************************************************
	ATMEGA 128 DEV
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: Atmega 128
Update:	  22122026
********************************************************************/
#include "atmega128_dev.h"

/*******************************************************************/
/********************** MAIN HARDWARE LAYER ************************/
/*******************************************************************/
static dev_atmega128 atmega128_setup = {
	// Indirect Address Register
	.gpiar = (Atmega128_GPIAR*) 0x001A,
	// Analog Comparator (AC)
	.ac = (Atmega128_AnalogComparator*) 0x0028,
	// Analog to Digital Converter (ADC)
	.adc = (Atmega128_AnalogToDigitalConverter*) 0x0024,
	// Boot loader (BOOT_LOAD)
	.bootload = (Atmega128_BootLoader*) 0x0068,
	// CPU Register (CPU)
	.cpu = (Atmega128_CPURegister*) 0x0054,
	// EEPROM (EEPROM)
	.eeprom = (Atmega128_Eeprom*) 0x003C,
	// External Interrupts (EXINT)
	.exint = (Atmega128_ExternalInterrupt*) 0x0058,
	// I/O Port (PORTA)
	.gpioa = (Atmega128_PORTA*) 0x0039,
	// I/O Port (PORTB)
	.gpiob = (Atmega128_PORTB*) 0x0036,
	// I/O Port (PORTC)
	.gpioc = (Atmega128_PORTC*) 0x0033,
	// I/O Port (PORTD)
	.gpiod = (Atmega128_PORTD*) 0x0030,
	// I/O Port (PORTE)
	.gpioe = (Atmega128_PORTE*) 0x0021,
	// I/O Port (PORTF)
	.gpiof = (Atmega128_PORTF*) 0x0020,
	// I/O Port (PORTG)
	.gpiog = (Atmega128_PORTG*) 0x0063,
	// JTAG Interface (JTAG)
	.jtag = (Atmega128_JtagInterface*) 0x0042,
	// Other Registers (MISC)
	.misc = (Atmega128_OtherRegister*) 0x0040,
	// Serial Peripheral Interface (SPI)
	.spi = (Atmega128_SerialPeripheralInterface*) 0x002D,
	// Timer/Counter, 16-bit (TC1)
	.tc1 = (Atmega128_TimerCounter1*) 0x0040,
	// Timer/Counter, 16-bit (TC3)
	.tc3 = (Atmega128_TimerCounter3*) 0x0040,
	// Timer/Counter, 8-bit (TC2)
	.tc2 = (Atmega128_TimerCounter2*) 0x0043,
	// Timer/Counter, 8-bit A sync (TC0)
	.tc0 = (Atmega128_TimerCounter0*) 0x0040,
	// Two Wire Serial Interface (TWI)
	.twi = (Atmega128_TwoWireSerialInterface*) 0x0070,
	// USART (USART0)
	.usart0 = (Atmega128_Usart0*) 0x0029,
	// USART (USART1)
	.usart1 = (Atmega128_Usart1*) 0x0098,
	// Watchdog Timer (WDT)
	.wdt = (Atmega128_WatchdogTimer*) 0x0041
};

dev_atmega128* dev(void){ return (dev_atmega128*) &atmega128_setup; }

/*** EOF ***/

