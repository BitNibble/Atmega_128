/**********************************************************************
    ATMEGA128 NATIVE MICROCHIP STUDIO (STK500v2 / AVR068) BOOTLOADER
Author:   <sergio.salazar.santos@gmail.com>
Hardware: ATmega128 @ 16 MHz (USART0: PE0=RXD0, PE1=TXD0 @ 115200 baud)
Boot Size: 2048 Bytes (1024 Words) @ 0x1F800 (HFUSE = 0xCC)
Linker:   -Wl,--section-start=.text=0x1F800 -nostartfiles
**********************************************************************/
#ifndef __AVR_ATmega128__
    #define __AVR_ATmega128__
#endif
#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/boot.h>
#include <avr/pgmspace.h>
#include <avr/wdt.h>
#include <util/delay.h>

/* STK500v2 Framing Constants (AVR068) */
#define MESSAGE_START           0x1B
#define TOKEN                   0x0E

/* STK500v2 Commands */
#define CMD_SIGN_ON             0x01
#define CMD_SET_PARAMETER       0x02
#define CMD_GET_PARAMETER       0x03
#define CMD_LOAD_ADDRESS        0x06
#define CMD_ENTER_PROGMODE_ISP  0x10
#define CMD_LEAVE_PROGMODE_ISP  0x11
#define CMD_CHIP_ERASE_ISP      0x12
#define CMD_PROGRAM_FLASH_ISP   0x13
#define CMD_READ_FLASH_ISP      0x14
#define CMD_SPI_MULTI           0x1D

/* STK500v2 Status */
#define STATUS_CMD_OK           0x00

static uint8_t msg_buf[280];

static void uart0_init(void)
{
    UCSR0A = (1 << U2X0);
    UBRR0H = 0;
    UBRR0L = 16; // 115200 baud @ 16 MHz
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // 8N1
}

static void uart0_putc(uint8_t c)
{
    while(!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

static uint8_t uart0_getc_timeout(uint8_t *out)
{
    uint32_t timeout = 800000UL; // ~2.0 second window on reset
    while(!(UCSR0A & (1 << RXC0))){
        if(--timeout == 0) return 0;
    }
    *out = UDR0;
    return 1;
}

static uint8_t uart0_getc(void)
{
    while(!(UCSR0A & (1 << RXC0)));
    return UDR0;
}

static void stk500v2_send(uint8_t seq, uint16_t len)
{
    uint8_t csum = MESSAGE_START ^ seq ^ (uint8_t)(len >> 8) ^ (uint8_t)len ^ TOKEN;
    uart0_putc(MESSAGE_START);
    uart0_putc(seq);
    uart0_putc((uint8_t)(len >> 8));
    uart0_putc((uint8_t)len);
    uart0_putc(TOKEN);

    for(uint16_t i = 0; i < len; i++){
        uart0_putc(msg_buf[i]);
        csum ^= msg_buf[i];
    }
    uart0_putc(csum);
}

static void app_start(void)
{
    UCSR0B = 0x00;
    UCSR0A = 0x00;
    boot_rww_enable();
    asm volatile("jmp 0x0000");
}

int main(void) __attribute__((naked, section(".init9")));
int main(void)
{
    uint8_t b, seq, csum;
    uint16_t len;
    uint32_t address = 0;

    asm volatile("clr __zero_reg__");
    SP = RAMEND;
    MCUSR = 0;
    wdt_disable();

    // Blink PC0 once to show bootloader is active
    DDRC  |= (1 << PC0);
    PORTC &= ~(1 << PC0);
    _delay_ms(50);
    PORTC |= (1 << PC0);

    uart0_init();

    // Wait ~2 seconds for Microchip Studio STK500 packet; otherwise jump to app
    if(!uart0_getc_timeout(&b) || b != MESSAGE_START){
        if(pgm_read_word_far(0x0000) != 0xFFFF){
            app_start();
        }
    }

    for(;;){
        if(b != MESSAGE_START){
            b = uart0_getc();
            continue;
        }

        seq  = uart0_getc();
        len  = ((uint16_t)uart0_getc() << 8);
        len |= uart0_getc();
        if(uart0_getc() != TOKEN || len > sizeof(msg_buf)){
            b = uart0_getc();
            continue;
        }

        csum = MESSAGE_START ^ seq ^ (uint8_t)(len >> 8) ^ (uint8_t)len ^ TOKEN;
        for(uint16_t i = 0; i < len; i++){
            msg_buf[i] = uart0_getc();
            csum ^= msg_buf[i];
        }
        if(uart0_getc() != csum){
            b = uart0_getc();
            continue;
        }

        uint8_t cmd = msg_buf[0];

        switch(cmd){
            case CMD_SIGN_ON:
            {
                // Microchip Studio expects exact "STK500_2" signature string
                const char sig[] = "STK500_2";
                msg_buf[0] = CMD_SIGN_ON;
                msg_buf[1] = STATUS_CMD_OK;
                msg_buf[2] = 8;
                for(uint8_t i = 0; i < 8; i++) msg_buf[3 + i] = sig[i];
                stk500v2_send(seq, 11);
                break;
            }

            case CMD_SET_PARAMETER:
                msg_buf[0] = CMD_SET_PARAMETER;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_GET_PARAMETER:
            {
                uint8_t param = msg_buf[1];
                msg_buf[0] = CMD_GET_PARAMETER;
                msg_buf[1] = STATUS_CMD_OK;
                // Hardware ver = 2, SW major = 2, SW minor = 0x0A, Vtarget = 50 (5.0V)
                if(param == 0x90)      msg_buf[2] = 0x02;
                else if(param == 0x91) msg_buf[2] = 0x02;
                else if(param == 0x92) msg_buf[2] = 0x0A;
                else if(param == 0x94) msg_buf[2] = 50;
                else                   msg_buf[2] = 0x00;
                stk500v2_send(seq, 3);
                break;
            }

            case CMD_ENTER_PROGMODE_ISP:
                msg_buf[0] = CMD_ENTER_PROGMODE_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_LEAVE_PROGMODE_ISP:
                msg_buf[0] = CMD_LEAVE_PROGMODE_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                _delay_ms(10);
                app_start();
                break;

            case CMD_CHIP_ERASE_ISP:
                // Erase Application Flash pages (0x00000 to 0x1F7FF)
                for(uint32_t addr = 0; addr < 0x1F800UL; addr += SPM_PAGESIZE){
                    boot_page_erase(addr);
                    boot_spm_busy_wait();
                }
                boot_rww_enable();
                msg_buf[0] = CMD_CHIP_ERASE_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_LOAD_ADDRESS:
                // STK500v2 sends 32-bit big-endian word address
                address  = ((uint32_t)(msg_buf[1] & 0x7F) << 24);
                address |= ((uint32_t)msg_buf[2] << 16);
                address |= ((uint32_t)msg_buf[3] << 8);
                address |= (uint32_t)msg_buf[4];
                address <<= 1; // Convert word address to byte address
                msg_buf[0] = CMD_LOAD_ADDRESS;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;

            case CMD_PROGRAM_FLASH_ISP:
            {
                uint16_t num_bytes = ((uint16_t)msg_buf[1] << 8) | msg_buf[2];
                if(address < 0x1F800UL){
                    boot_page_erase(address);
                    boot_spm_busy_wait();

                    for(uint16_t i = 0; i < num_bytes; i += 2){
                        uint16_t w = msg_buf[10 + i] | ((uint16_t)msg_buf[10 + i + 1] << 8);
                        boot_page_fill(address + i, w);
                    }

                    boot_page_write(address);
                    boot_spm_busy_wait();
                    boot_rww_enable();
                }
                address += num_bytes;
                msg_buf[0] = CMD_PROGRAM_FLASH_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;
            }

            case CMD_READ_FLASH_ISP:
            {
                uint16_t num_bytes = ((uint16_t)msg_buf[1] << 8) | msg_buf[2];
                msg_buf[0] = CMD_READ_FLASH_ISP;
                msg_buf[1] = STATUS_CMD_OK;
                for(uint16_t i = 0; i < num_bytes; i++){
                    msg_buf[2 + i] = pgm_read_byte_far(address + i);
                }
                msg_buf[2 + num_bytes] = STATUS_CMD_OK;
                address += num_bytes;
                stk500v2_send(seq, num_bytes + 3);
                break;
            }

            case CMD_SPI_MULTI:
            {
                // Microchip Studio queries device signature via raw SPI Read Signature commands (0x30)
                uint8_t num_rx = msg_buf[2];
                uint8_t spi_cmd = msg_buf[4];
                uint8_t sig_idx = msg_buf[6];
                uint8_t resp = 0x00;

                if(spi_cmd == 0x30){
                    if(sig_idx == 0)      resp = 0x1E; // Atmel
                    else if(sig_idx == 1) resp = 0x97; // ATmega128
                    else if(sig_idx == 2) resp = 0x02;
                }

                msg_buf[0] = CMD_SPI_MULTI;
                msg_buf[1] = STATUS_CMD_OK;
                for(uint8_t i = 0; i < num_rx; i++) msg_buf[2 + i] = 0x00;
                if(num_rx >= 4) msg_buf[5] = resp; // 4th SPI byte holds signature byte
                msg_buf[2 + num_rx] = STATUS_CMD_OK;
                stk500v2_send(seq, num_rx + 3);
                break;
            }

            default:
                msg_buf[0] = cmd;
                msg_buf[1] = STATUS_CMD_OK;
                stk500v2_send(seq, 2);
                break;
        }

        b = uart0_getc();
    }
}

