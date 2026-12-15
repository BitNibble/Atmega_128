/**********************************************************************
    KEYPAD (Arbitrary-Pin 4x4 Matrix Keypad with Per-Row HL & Live Print)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: All (ATmega1284P / ATmega32U4 / ATmega328P)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "keypad.h"

/*** Lookup Tables (Stored in Flash) ***/
static const uint8_t KEYPAD_ROW_PINS[KEYPADLINES] = {
    KEYPADLINE_1, KEYPADLINE_2, KEYPADLINE_3, KEYPADLINE_4
};

static const uint8_t KEYPAD_COL_PINS[KEYPADCOLUMNS] = {
    KEYPADDATA_1, KEYPADDATA_2, KEYPADDATA_3, KEYPADDATA_4
};

static const char KEYPAD_VALUE[KEYPADLINES][KEYPADCOLUMNS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

/*** Procedure & Function Declaration ***/
static char KEYPAD_getkey(keypad_par* par);
static void KEYPAD_read(keypad_par* par);
static void KEYPAD_flush(keypad_par* par);

/*** Shared V-Table ***/
static keypad_run run_setup = {
    .getkey = KEYPAD_getkey,
    .read   = KEYPAD_read,
    .flush  = KEYPAD_flush
};

/*** Constructor ***/
KEYPAD_Handle keypad_enable(volatile uint8_t* ddr, volatile uint8_t* pin, volatile uint8_t* port)
{
    uint8_t col_mask = (1 << KEYPADDATA_1) | (1 << KEYPADDATA_2) | (1 << KEYPADDATA_3) | (1 << KEYPADDATA_4);
    uint8_t row_mask = (1 << KEYPADLINE_1) | (1 << KEYPADLINE_2) | (1 << KEYPADLINE_3) | (1 << KEYPADLINE_4);

    // Idle state: All rows High-Z input with pull-ups, all columns input with pull-ups
    *ddr  &= ~(row_mask | col_mask);
    *port |=  (row_mask | col_mask);

    KEYPAD_Handle setup = {
        .par = {
            .ddr        = ddr,
            .pin        = pin,
            .port       = port,
            .row_prev   = {col_mask, col_mask, col_mask, col_mask},
            .str_index  = 0,
            .string_buf = {0},
            .endstr     = {' ', '\0'},
            .character  = ' ',
            .print      = NULL,
            .string     = NULL
        },
        .run = &run_setup
    };

    setup.par.print  = setup.par.endstr;
    setup.par.string = setup.par.endstr;

    return setup;
}

/*** Procedure & Function Definition ***/
static char KEYPAD_getkey(keypad_par* par)
{
    uint8_t col_mask = (1 << KEYPADDATA_1) | (1 << KEYPADDATA_2) | (1 << KEYPADDATA_3) | (1 << KEYPADDATA_4);
    char c = 0;

    for(uint8_t r = 0; r < KEYPADLINES; r++){
        uint8_t r_bit = (uint8_t)(1U << KEYPAD_ROW_PINS[r]);

        // Drive current row LOW, sample columns, then return row to High-Z
        *par->ddr  |= r_bit;
        *par->port &= ~r_bit;
        asm volatile("nop\n\t nop\n\t");

        uint8_t now = (*par->pin) & col_mask;
        uint8_t hl  = (now ^ par->row_prev[r]) & par->row_prev[r]; // High-to-Low edge
        par->row_prev[r] = now;

        *par->ddr  &= ~r_bit;
        *par->port |= r_bit;

        if(hl){
            for(uint8_t col = 0; col < KEYPADCOLUMNS; col++){
                if(hl == (uint8_t)(1U << KEYPAD_COL_PINS[col])){
                    c = KEYPAD_VALUE[r][col];
                }
            }
        }
    }
    return c;
}

static void KEYPAD_read(keypad_par* par)
{
    char c = KEYPAD_getkey(par);
    if(c){
        par->character = c;
        if(c == KEYPADENTERKEY){
            par->string_buf[par->str_index] = '\0';
            par->str_index = 0;
            par->print  = par->endstr;
            par->string = par->string_buf; // Shift completed string out
        } else {
            if(par->str_index >= KEYPADSTRINGSIZE){
                par->str_index = 0;
            }
            par->string_buf[par->str_index++] = c;
            par->string_buf[par->str_index]   = '\0';
            par->print  = par->string_buf; // Live entry for LCD echo
            par->string = par->endstr;
        }
    }
}

static void KEYPAD_flush(keypad_par* par)
{
    par->str_index     = 0;
    par->string_buf[0] = '\0';
    par->character     = ' ';
    par->print         = par->endstr;
    par->string        = par->endstr;
}

/*** EOF ***/

