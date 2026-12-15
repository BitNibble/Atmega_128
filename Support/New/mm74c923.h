/**********************************************************************
    MM74C923 (20/40-Key Shifted Matrix Keypad Encoder with OE & Buffer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: 74C923
Date:     10/12/2026
**********************************************************************/
#ifndef _MM74C923_H_
	#define _MM74C923_H_

/*** Library ***/
#include "mcu_device.h"
#include "explode.h"

/*** Constant & Macro ***/
#define MM74C923_DATA_OUT_A         7 // IC pin 19 (LSB)
#define MM74C923_DATA_OUT_B         6 // IC pin 18
#define MM74C923_DATA_OUT_C         5 // IC pin 17
#define MM74C923_DATA_OUT_D         4 // IC pin 16
#define MM74C923_DATA_OUT_E         3 // IC pin 15
#define MM74C923_EXTRA_DATA_OUT_PIN 2 // External shift/page bit (MSB)
#define MM74C923_OUTPUT_ENABLE      1 // IC pin 14 (Active-Low OE)
#define MM74C923_DATA_AVAILABLE     0 // IC pin 13 (DA)
#define MM74C923_KEY_BUFFER_SIZE    16

/*** Parameters (Per-Instance State) ***/
typedef struct {
    EXPLODE_Handle edge;
    volatile uint8_t* ddr;
    volatile uint8_t* pin;
    volatile uint8_t* port;
    uint8_t key_index;
    uint8_t buf_index;
    char buffer[MM74C923_KEY_BUFFER_SIZE + 1];
    char* data_ptr;
} mm74c923_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    void (*activate)(mm74c923_par* par);
    char (*getch)(mm74c923_par* par);
    char* (*gets)(mm74c923_par* par);
    char* (*data)(mm74c923_par* par);
    void (*data_clear)(mm74c923_par* par);
} mm74c923_run;

/*** Multi-Instance Handle ***/
typedef struct {
    mm74c923_par par;
    mm74c923_run* run;
} MM74C923_Handle;

MM74C923_Handle mm74c923_enable(volatile uint8_t* ddr, volatile uint8_t* pin, volatile uint8_t* port);

#endif
/*** EOF ***/

