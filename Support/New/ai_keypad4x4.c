/**********************************************************************
    KEYPAD4X4 (Raw 4x4 Matrix Keypad with Debounce & Line Buffer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: All (ATmega1284P / ATmega32U4 / ATmega328P)
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "keypad4x4.h"

/*** Default 4x4 Keypad Layout (Stored in Flash) ***/
static const char KEYPAD4X4_DEFAULT_MAP[16] = {
    '1', '2', '3', 'A',
    '4', '5', '6', 'B',
    '7', '8', '9', 'C',
    '*', '0', '#', 'D'
};

static char KEYPAD4X4_EMPTY_STR[] = "";

/*** Procedure & Function Declaration ***/
static uint8_t KEYPAD4X4_scan(keypad4x4_par* par);
static char KEYPAD4X4_getch(keypad4x4_par* par);
static char* KEYPAD4X4_gets(keypad4x4_par* par);
static char* KEYPAD4X4_data(keypad4x4_par* par);
static void KEYPAD4X4_data_clear(keypad4x4_par* par);
static void KEYPAD4X4_set_keymap(keypad4x4_par* par, const char* map16);
static void KEYPAD4X4_set_enter_key(keypad4x4_par* par, char enter_char);

/*** Shared V-Table ***/
static keypad4x4_run run_setup = {
    .scan          = KEYPAD4X4_scan,
    .getch         = KEYPAD4X4_getch,
    .gets          = KEYPAD4X4_gets,
    .data          = KEYPAD4X4_data,
    .data_clear    = KEYPAD4X4_data_clear,
    .set_keymap    = KEYPAD4X4_set_keymap,
    .set_enter_key = KEYPAD4X4_set_enter_key
};

/*** Constructor ***/
KEYPAD4X4_Handle keypad4x4_enable(volatile uint8_t* ddr, volatile uint8_t* pin, volatile uint8_t* port)
{
    // Idle state: All 8 pins as inputs with internal pull-ups enabled
    *ddr  = 0x00;
    *port = 0xFF;

    KEYPAD4X4_Handle setup = {
        .par = {
            .ddr          = ddr,
            .pin          = pin,
            .port         = port,
            .raw_code     = KEYPAD4X4_NO_KEY,
            .last_scan    = KEYPAD4X4_NO_KEY,
            .stable_count = 0,
            .key_locked   = 0,
            .enter_key    = '#',
            .keymap       = KEYPAD4X4_DEFAULT_MAP,
            .buf_index    = 0,
            .buffer       = {0},
            .data_ptr     = KEYPAD4X4_EMPTY_STR
        },
        .run = &run_setup
    };

    return setup;
}

/*** Procedure & Function Definition ***/
static uint8_t KEYPAD4X4_scan(keypad4x4_par* par)
{
    uint8_t found = KEYPAD4X4_NO_KEY;

    for(uint8_t row = 0; row < 4U; row++){
        uint8_t row_bit = (uint8_t)(1U << row);

        // Drive only current row LOW (DDR=1, PORT=0); keep other rows High-Z with pull-ups
        *par->ddr  = row_bit;
        *par->port = (uint8_t)(~row_bit);

        // Short settling delay for parasitic line capacitance (~125 ns @ 16 MHz)
        asm volatile("nop\n\t nop\n\t");

        // Read upper nibble columns (active-low when pressed)
        uint8_t cols = (uint8_t)((~(*par->pin)) & KEYPAD4X4_COL_MASK);
        if(cols){
            for(uint8_t col = 0; col < 4U; col++){
                if(cols & (1U << (col + 4U))){
                    found = (uint8_t)((row * 4U) + col);
                    break;
                }
            }
            if(found != KEYPAD4X4_NO_KEY) break;
        }
    }

    // Return all pins to safe High-Z input with pull-ups
    *par->ddr  = 0x00;
    *par->port = 0xFF;

    par->raw_code = found;
    return found;
}

static char KEYPAD4X4_getch(keypad4x4_par* par)
{
    uint8_t current = KEYPAD4X4_scan(par);

    if(current == KEYPAD4X4_NO_KEY){
        par->last_scan    = KEYPAD4X4_NO_KEY;
        par->stable_count = 0;
        par->key_locked   = 0;
        return '\0';
    }

    if(current == par->last_scan){
        if(par->stable_count < KEYPAD4X4_DEBOUNCE_TICKS){
            par->stable_count++;
        } else if(!par->key_locked){
            par->key_locked = 1;
            return (par->keymap && current < 16U) ? par->keymap[current] : '\0';
        }
    } else {
        par->last_scan    = current;
        par->stable_count = 1;
    }

    return '\0';
}

static char* KEYPAD4X4_gets(keypad4x4_par* par)
{
    char c = KEYPAD4X4_getch(par);

    if(c == par->enter_key){
        par->buf_index = 0;
    } else if(c != '\0'){
        if(par->buf_index < (KEYPAD4X4_BUFFER_SIZE - 1U)){
            par->buffer[par->buf_index++] = c;
            par->buffer[par->buf_index]   = '\0';
        }
    }
    return par->buffer;
}

static char* KEYPAD4X4_data(keypad4x4_par* par)
{
    if(par->buf_index){
        par->data_ptr = KEYPAD4X4_EMPTY_STR;
    } else {
        par->data_ptr = par->buffer;
    }
    return par->data_ptr;
}

static void KEYPAD4X4_data_clear(keypad4x4_par* par)
{
    par->buf_index = 0;
    par->buffer[0] = '\0';
    par->data_ptr  = KEYPAD4X4_EMPTY_STR;
}

static void KEYPAD4X4_set_keymap(keypad4x4_par* par, const char* map16)
{
    if(map16){
        par->keymap = map16;
    }
}

static void KEYPAD4X4_set_enter_key(keypad4x4_par* par, char enter_char)
{
    par->enter_key = enter_char;
}

/*** EOF ***/

