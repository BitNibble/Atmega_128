/**********************************************************************
    KEYPAD4X4 (Raw 4x4 Matrix Keypad with Debounce & Line Buffer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: All (ATmega1284P / ATmega32U4 / ATmega328P)
Date:     10/12/2026
**********************************************************************/
#ifndef _KEYPAD4X4_H_
	#define _KEYPAD4X4_H_

/*** Library ***/
#include "mcu_device.h"

/*** Constant & Macro ***/
#define KEYPAD4X4_NO_KEY         0xFF
#define KEYPAD4X4_ROW_MASK       0x0F // Lower nibble: R0..R3 (bits 0..3)
#define KEYPAD4X4_COL_MASK       0xF0 // Upper nibble: C0..C3 (bits 4..7)
#define KEYPAD4X4_BUFFER_SIZE    16
#define KEYPAD4X4_DEBOUNCE_TICKS 3    // Consecutive identical scans to accept key

/*** Parameters (Per-Instance State) ***/
typedef struct {
    volatile uint8_t* ddr;
    volatile uint8_t* pin;
    volatile uint8_t* port;

    uint8_t raw_code;          // Raw key index (0..15) or 0xFF if none
    uint8_t last_scan;         // Previous scan result for debouncing
    uint8_t stable_count;      // Consecutive matching scan counter
    uint8_t key_locked;        // 1 while key remains held down (prevents repeat)
    char enter_key;            // Termination key for gets()/data() (default '#')
    const char* keymap;        // 16-char lookup table

    uint8_t buf_index;
    char buffer[KEYPAD4X4_BUFFER_SIZE + 1];
    char* data_ptr;
} keypad4x4_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*scan)(keypad4x4_par* par);        // Raw 0..15 key index (0xFF if none)
    char (*getch)(keypad4x4_par* par);          // Debounced single-shot char ('\0' if none)
    char* (*gets)(keypad4x4_par* par);          // Accumulate string until enter_key
    char* (*data)(keypad4x4_par* par);          // Returns completed string after enter_key
    void (*data_clear)(keypad4x4_par* par);     // Clear input buffer
    void (*set_keymap)(keypad4x4_par* par, const char* map16);
    void (*set_enter_key)(keypad4x4_par* par, char enter_char);
} keypad4x4_run;

/*** Multi-Instance Handle ***/
typedef struct {
    keypad4x4_par par;
    keypad4x4_run* run;
} KEYPAD4X4_Handle;

KEYPAD4X4_Handle keypad4x4_enable(volatile uint8_t* ddr, volatile uint8_t* pin, volatile uint8_t* port);

#endif
/*** EOF ***/

