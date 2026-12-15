/************************************************************************
    MM74C923 (20-Key 4x5 Matrix Keypad Encoder)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: All (ATmega1284P / ATmega32U4 / STM32G4)
Date:     10/12/2026
************************************************************************/
#ifndef _MM74C923_H_
	#define _MM74C923_H_

/*** Library ***/
#include "mcu_device.h"

/*** Constant & Macro ***/
#define MM74C923_NO_KEY   0xFF
#define MM74C923_KEY_MASK 0x1F // 5-bit output (A, B, C, D, E -> 0..19)

/*** Parameters (Per-Instance State) ***/
typedef struct {
    volatile uint8_t* data_pin_reg; // Input PINx register for 5-bit code (A..E)
    volatile uint8_t* da_pin_reg;   // Input PINx register for DA (Data Available)
    uint8_t data_shift;             // Bit offset of bit A (e.g., 0 if PA0..PA4, 2 if PA2..PA6)
    uint8_t da_mask;                // Bit mask for DA pin (e.g., (1 << 5))

    uint8_t da_prev;                // Previous DA state for edge detection
    uint8_t raw_code;               // Last raw 5-bit key code (0..19)
    char key_char;                  // Last mapped ASCII character ('\0' if none)
    volatile uint8_t new_key_flag;  // 1 when a new key press was captured
    const char* keymap;             // Optional 20-char lookup table
} mm74c923_par;

/*** V-Table (Shared in Flash) ***/
typedef const struct {
    uint8_t (*update)(mm74c923_par* par);        // Poll DA rising edge; returns 1 on new key
    void (*isr_capture)(mm74c923_par* par);      // Call directly inside DA External Interrupt ISR
    uint8_t (*available)(mm74c923_par* par);     // Check if unread key is waiting
    char (*get_char)(mm74c923_par* par);         // Read & consume mapped char ('\0' if none)
    uint8_t (*get_code)(mm74c923_par* par);      // Read & consume raw 0..19 code (0xFF if none)
    uint8_t (*is_pressed)(mm74c923_par* par);    // Live level of DA pin (1 = key currently held)
    void (*set_keymap)(mm74c923_par* par, const char* map20);
} mm74c923_run;

/*** Multi-Instance Handle ***/
typedef struct {
    mm74c923_par par;
    mm74c923_run* run;
} MM74C923_Handle;

MM74C923_Handle MM74C923_enable(
    volatile uint8_t* data_ddr,
    volatile uint8_t* data_port,
    volatile uint8_t* data_pin,
    uint8_t data_shift,
    volatile uint8_t* da_ddr,
    volatile uint8_t* da_port,
    volatile uint8_t* da_pin,
    uint8_t da_bit
);

#endif
/*** EOF ***/

