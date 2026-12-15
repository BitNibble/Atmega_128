/************************************************************************
    MM74C923 (20-Key 4x5 Matrix Keypad Encoder)
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: All (ATmega1284P / ATmega32U4 / STM32G4)
Date:     10/12/2026
************************************************************************/
/*** Library ***/
#include "mm74c923.h"

/*** Default 20-Key Map (0..19) ***/
static const char default_keymap[20] = {
    '1', '2', '3', 'A', 'F',
    '4', '5', '6', 'B', 'E',
    '7', '8', '9', 'C', 'D',
    '*', '0', '#', 'U', 'L'
};

/*** Procedure & Function Declaration ***/
static uint8_t MM74C923_update(mm74c923_par* par);
static void MM74C923_isr_capture(mm74c923_par* par);
static uint8_t MM74C923_available(mm74c923_par* par);
static char MM74C923_get_char(mm74c923_par* par);
static uint8_t MM74C923_get_code(mm74c923_par* par);
static uint8_t MM74C923_is_pressed(mm74c923_par* par);
static void MM74C923_set_keymap(mm74c923_par* par, const char* map20);

/*** Shared V-Table ***/
static mm74c923_run run_setup = {
    .update      = MM74C923_update,
    .isr_capture = MM74C923_isr_capture,
    .available   = MM74C923_available,
    .get_char    = MM74C923_get_char,
    .get_code    = MM74C923_get_code,
    .is_pressed  = MM74C923_is_pressed,
    .set_keymap  = MM74C923_set_keymap
};

/*** Constructor ***/
MM74C923_Handle MM74C923_enable(
    volatile uint8_t* data_ddr,
    volatile uint8_t* data_port,
    volatile uint8_t* data_pin,
    uint8_t data_shift,
    volatile uint8_t* da_ddr,
    volatile uint8_t* da_port,
    volatile uint8_t* da_pin,
    uint8_t da_bit
)
{
    uint8_t data_mask = (uint8_t)(MM74C923_KEY_MASK << data_shift);
    uint8_t da_mask   = (uint8_t)(1U << da_bit);

    // Configure 5 data pins (A..E) and DA pin as inputs (high-Z, MM74C923 drives active push-pull)
    if(data_ddr)  *data_ddr  &= ~data_mask;
    if(data_port) *data_port &= ~data_mask;

    if(da_ddr)    *da_ddr    &= ~da_mask;
    if(da_port)   *da_port   &= ~da_mask;

    MM74C923_Handle setup = {
        .par = {
            .data_pin_reg = data_pin,
            .da_pin_reg   = da_pin,
            .data_shift   = data_shift,
            .da_mask      = da_mask,
            .da_prev      = 0,
            .raw_code     = MM74C923_NO_KEY,
            .key_char     = '\0',
            .new_key_flag = 0,
            .keymap       = default_keymap
        },
        .run = &run_setup
    };

    return setup;
}

/*** Procedure & Function Definition ***/
static void MM74C923_latch(mm74c923_par* par)
{
    uint8_t code = ((*par->data_pin_reg) >> par->data_shift) & MM74C923_KEY_MASK;
    par->raw_code = code;
    if(par->keymap && code < 20U){
        par->key_char = par->keymap[code];
    } else {
        par->key_char = '\0';
    }
    par->new_key_flag = 1;
}

static uint8_t MM74C923_update(mm74c923_par* par)
{
    uint8_t da_now = ((*par->da_pin_reg) & par->da_mask) ? 1U : 0U;

    // Detect rising edge of DA (0 -> 1)
    if(da_now && !par->da_prev){
        MM74C923_latch(par);
    }
    par->da_prev = da_now;

    return par->new_key_flag;
}

static void MM74C923_isr_capture(mm74c923_par* par)
{
    MM74C923_latch(par);
    par->da_prev = 1U;
}

static uint8_t MM74C923_available(mm74c923_par* par)
{
    return par->new_key_flag;
}

static char MM74C923_get_char(mm74c923_par* par)
{
    if(!par->new_key_flag) return '\0';
    par->new_key_flag = 0;
    return par->key_char;
}

static uint8_t MM74C923_get_code(mm74c923_par* par)
{
    if(!par->new_key_flag) return MM74C923_NO_KEY;
    par->new_key_flag = 0;
    return par->raw_code;
}

static uint8_t MM74C923_is_pressed(mm74c923_par* par)
{
    return ((*par->da_pin_reg) & par->da_mask) ? 1U : 0U;
}

static void MM74C923_set_keymap(mm74c923_par* par, const char* map20)
{
    if(map20){
        par->keymap = map20;
    }
}

/*** EOF ***/

