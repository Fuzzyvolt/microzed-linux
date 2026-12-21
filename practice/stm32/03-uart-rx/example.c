/*
 * Worked example for project 03: a water level sensor on USART2 sends
 * "$47*", which means 47 cm. An interrupt catches each character.
 * It runs on the laptop, with a pretend chip (example.h): make example
 * practice/visual/uart-rx.html runs it line by line and explains it.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "example.h"

volatile uint8_t byte;
volatile bool fresh = false;
int number = 0;

void sensor_init(void)
{
    USART2->BRR = 64000000 / 115200;
    USART2->CR1 = USART_CR1_UE
        | USART_CR1_RE
        | USART_CR1_RXNEIE_RXFNEIE;
    NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void)
{
    if (USART2->ISR
        & USART_ISR_RXNE_RXFNE) {
        byte = (uint8_t)USART2->RDR;
        fresh = true;
    }
}

bool take(char c)
{
    if (c == '$') {
        number = 0;
    } else if (c == '*') {
        return true;
    } else {
        number = number * 10
            + (c - '0');
    }
    return false;
}

int main(void)
{
    bool done = false;

    sensor_init();
    while (!done) {
        other_work();
        if (fresh) {
            fresh = false;
            done = take((char)byte);
        }
    }
    printf("level %d cm\n", number);
    return 0;
}
