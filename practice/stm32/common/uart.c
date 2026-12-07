/*
 * uart.c - USART3 to the ST-LINK's USB serial port, 115200 baud, 8N1,
 * polling only (no interrupts). Given.
 *
 * On the laptop it shows up as /dev/ttyACM0 (see the track README).
 */
#include "board.h"

#define BAUD 115200u

void uart_init(void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIODEN;    /* port D: the pins */
    RCC->APB1LENR |= RCC_APB1LENR_USART3EN; /* the USART itself */
    (void)RCC->APB1LENR;

    /* PD8 (TX) and PD9 (RX): MODER 10 = alternate function, AF7 = USART3.
     * Pins 8..15 have their AF number in AFR[1] (AFRH), 4 bits each. */
    GPIOD->MODER = (GPIOD->MODER & ~((3uL << 16) | (3uL << 18))) | (2uL << 16) | (2uL << 18);
    GPIOD->AFR[1] = (GPIOD->AFR[1] & ~((0xFuL << 0) | (0xFuL << 4))) | (7uL << 0) | (7uL << 4);

    /* 64 MHz / 115200 = 555.6 -> 556 (rounded: + BAUD / 2). Error 0.08 %. */
    USART3->CR1 = 0;
    USART3->BRR = (PCLK1_HZ + BAUD / 2u) / BAUD;
    USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void uart_putc(char c)
{
    while ((USART3->ISR & USART_ISR_TXE_TXFNF) == 0u) {     /* wait for room */
    }
    USART3->TDR = (uint8_t)c;
}

void uart_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            uart_putc('\r');
        }
        uart_putc(*text);
        text++;
    }
}

void uart_put_u32(uint32_t value)
{
    char digits[10];
    int n = 0;

    do {
        digits[n] = (char)('0' + (value % 10u));
        n++;
        value = value / 10u;
    } while (value != 0u);
    while (n > 0) {
        n--;
        uart_putc(digits[n]);
    }
}

void uart_put_hex32(uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    int shift;

    uart_puts("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        uart_putc(hex[(value >> shift) & 0xFu]);
    }
}

int uart_try_getc(void)
{
    if ((USART3->ISR & USART_ISR_ORE) != 0u) {
        USART3->ICR = USART_ICR_ORECF;      /* a byte was lost: clear the flag or receiving stops */
    }
    if ((USART3->ISR & USART_ISR_RXNE_RXFNE) == 0u) {
        return -1;
    }
    return (int)(USART3->RDR & 0xFFu);
}
