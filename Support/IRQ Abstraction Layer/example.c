#include "atmega128.h"
#include "atmega128_irq.h"

void on_timer3_compa(void) {
    dev()->gpiob->port.var ^= (1 << 0);
}

void on_usart1_rx(void) {
    uint8_t rx = dev()->usart1->udr1.var;
    // process rx
}

int main(void) {
    irq()->timer->timer3->compa = on_timer3_compa;
    irq()->uart->usart1->rxc    = on_usart1_rx;

    sei();
    while (1) {
    }
}

