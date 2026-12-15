/**********************************************************************
    KEYPAD (Arbitrary-Pin 4x4 Matrix Keypad with Per-Row HL & Live Print)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: All (ATmega1284P / ATmega32U4 / ATmega328P)
Date:     10/12/2026
**********************************************************************/
#ifndef _KEYPAD_H_
	#define _KEYPAD_H_

/*** Library ***/
#include "mcu_device.h"

/*** Global Constant & Macro ***/
#define KEYPADLINES      4
#define KEYPADCOLUMNS    4
#define KEYPADLINE_1     7
#define KEYPADLINE_2     0
#define KEYPADLINE_3     1
#define KEYPADLINE_4     3
#define KEYPADDATA_1     2
#define KEYPADDATA_2     4
#define KEYPADDATA_3     5
#define KEYPADDATA_4     6
#define KEYPADSTRINGSIZE 6
#define KEYPADENTERKEY   'D'

/*** Parameter (Per-Instance State) ***/
typedef struct {
    volatile uint8_t* ddr;
    volatile uint8_t* pin;
    volatile uint8_t* port;

    uint8_t row_prev[KEYPADLINES];
    uint8_t str_index;
    char string_buf[KEYPADSTRINGSIZE + 1];
    char endstr[2];

    char character;
    char* print;
    char* string;
} keypad_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    char (*getkey)(keypad_par* par);
    void (*read)(keypad_par* par);
    void (*flush)(keypad_par* par);
} keypad_run;

/*** Multi-Instance Handle ***/
typedef struct {
    keypad_par par;
    keypad_run* run;
} KEYPAD_Handle;

KEYPAD_Handle keypad_enable(volatile uint8_t* ddr, volatile uint8_t* pin, volatile uint8_t* port);

#endif
/*** EOF ***/

