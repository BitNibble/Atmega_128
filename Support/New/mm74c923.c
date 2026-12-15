/**********************************************************************
    MM74C923 (20/40-Key Shifted Matrix Keypad Encoder with OE & Buffer)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: 74C923
Date:     10/12/2026
**********************************************************************/
/*** Library ***/
#include "mm74c923.h"

/*** Lookup Table (Stored in Flash via PROGMEM or const) ***/
static const char MM74C923_KEY_CODE[53] = {
    'A', 'B', 'C', 'E', 'G', 'H', 'I', 'J', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'V', 'X', 'Y', 'Z',
    '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0',
    'L', '-', '+', 'F', '7', '8', '9', '#',
    '4', '5', '6', 'U', '1', '2', '3', 'D',
    '0', '/', '.', '*', '\0'
};
static char MM74C923_EMPTY_STR[] = "";

/*** Procedure & Function Declaration ***/
static void MM74C923_activate(mm74c923_par* par);
static char MM74C923_getch(mm74c923_par* par);
static char* MM74C923_gets(mm74c923_par* par);
static char* MM74C923_data(mm74c923_par* par);
static void MM74C923_data_clear(mm74c923_par* par);

/*** Shared V-Table ***/
static mm74c923_run run_setup = {
    .activate   = MM74C923_activate,
    .getch      = MM74C923_getch,
    .gets       = MM74C923_gets,
    .data       = MM74C923_data,
    .data_clear = MM74C923_data_clear
};

/*** Constructor ***/
MM74C923_Handle mm74c923_enable(volatile uint8_t* ddr, volatile uint8_t* pin, volatile uint8_t* port)
{
    *ddr  = (1 << MM74C923_OUTPUT_ENABLE); // OE as output, all data + DA pins as inputs
    *port = 0xFF;                          // Keep OE high (tri-stated) and pull-ups active

    MM74C923_Handle setup = {
        .par = {
            .edge      = EXPLODE_enable(),
            .ddr       = ddr,
            .pin       = pin,
            .port      = port,
            .key_index = 52,
            .buf_index = 0,
            .buffer    = {0},
            .data_ptr  = MM74C923_EMPTY_STR
        },
        .run = &run_setup
    };

    return setup;
}

/*** Procedure & Function Definition ***/
static void MM74C923_activate(mm74c923_par* par)
{
    par->edge.run->update(&par->edge.par, *par->pin);
}

static char MM74C923_getch(mm74c923_par* par)
{
    uint8_t c, idx = 0;

    if(par->edge.par.LH & (1 << MM74C923_DATA_AVAILABLE)){
        *par->port &= ~(1 << MM74C923_OUTPUT_ENABLE); // Enable 74C923 outputs
        asm volatile("nop\n\t nop\n\t");              // ~125 ns propagation delay @ 16 MHz
        c = *par->pin;
        *par->port |= (1 << MM74C923_OUTPUT_ENABLE);  // Tri-state 74C923 outputs again

        if(c & (1 << MM74C923_DATA_OUT_A))         idx |= 1;
        if(c & (1 << MM74C923_DATA_OUT_B))         idx |= 2;
        if(c & (1 << MM74C923_DATA_OUT_C))         idx |= 4;
        if(c & (1 << MM74C923_DATA_OUT_D))         idx |= 8;
        if(c & (1 << MM74C923_DATA_OUT_E))         idx |= 16;
        if(c & (1 << MM74C923_EXTRA_DATA_OUT_PIN)) idx |= 32;

        par->key_index = (idx < 52U) ? idx : 52U;
    } else {
        par->key_index = 52U;
    }

    return MM74C923_KEY_CODE[par->key_index];
}

static char* MM74C923_gets(mm74c923_par* par)
{
    char c = MM74C923_getch(par);

    if(c == '*'){ // Enter key completes entry
        par->buf_index = 0;
    } else if(c != '\0'){
        if(par->buf_index < (MM74C923_KEY_BUFFER_SIZE - 1)){
            par->buffer[par->buf_index++] = c;
            par->buffer[par->buf_index]   = '\0';
        }
    }
    return par->buffer;
}

static char* MM74C923_data(mm74c923_par* par)
{
    if(par->buf_index){
        par->data_ptr = MM74C923_EMPTY_STR;
    } else {
        par->data_ptr = par->buffer;
    }
    return par->data_ptr;
}

static void MM74C923_data_clear(mm74c923_par* par)
{
    par->buf_index    = 0;
    par->buffer[0]    = '\0';
    par->data_ptr     = MM74C923_EMPTY_STR;
}

/*** EOF ***/

