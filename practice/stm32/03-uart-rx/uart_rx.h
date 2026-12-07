/*
 * uart_rx.h - project 03. Do not change this file; write exercise.c.
 *
 * USART3 receives at 115200 baud: a new byte every 87 us. Its receive
 * register (RDR) holds ONE byte. If the program doesn't read it before the
 * next byte has arrived, that byte is lost (an "overrun", flag ORE).
 * A main loop that is sometimes busy for milliseconds can't keep up, so an
 * interrupt takes each byte as it arrives and puts it in a ring buffer
 * (kata 01). The main loop takes bytes out whenever it has time:
 *
 *   PD9 --> USART3 RDR --RXNE interrupt--> USART3_IRQHandler --rb_put--> [ ring ]
 *                                                                          |
 *   main loop:  c = uart_getc()  <------------------------------rb_get-----+
 *               line_add(&line, c) -> a whole line -> run the command
 *
 * Registers (RM0468, "USART registers"):
 *   USART3->CR1  bit RXNEIE (USART_CR1_RXNEIE_RXFNEIE): interrupt when RDR is full
 *   USART3->ISR  bit RXNE (USART_ISR_RXNE_RXFNE): a byte is waiting in RDR
 *                bit ORE  (USART_ISR_ORE): a byte was lost. Its interrupt is enabled
 *                         by RXNEIE too, and it stays set until you write
 *                         USART_ICR_ORECF to USART3->ICR.
 *   USART3->RDR  reading it takes the byte and clears RXNE
 * NVIC: NVIC_EnableIRQ(USART3_IRQn) lets the interrupt reach the CPU.
 */
#ifndef UART_RX_H
#define UART_RX_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

/* ---- ring buffer: kata 01 with a bigger size ----
 * One slot always stays empty: 64 slots hold 63 bytes.
 * head is written only by the ISR, tail only by the main loop. A 32-bit
 * aligned load or store is a single instruction on the Cortex-M7, so each
 * index is always read whole. */
#define RX_SIZE 64u

typedef struct {
    uint8_t data[RX_SIZE];
    volatile uint32_t head;     /* next slot to write (ISR) */
    volatile uint32_t tail;     /* next slot to read (main loop) */
} rx_buffer_t;

void rb_init(rx_buffer_t *rb);
bool rb_put(rx_buffer_t *rb, uint8_t byte);     /* false if full */
bool rb_get(rx_buffer_t *rb, uint8_t *out);     /* false if empty */

/* ---- the receive interrupt ---- */
extern rx_buffer_t g_rx;                /* the ring the ISR fills */
extern volatile uint32_t g_rx_dropped;  /* bytes lost: the ring was full */
extern volatile uint32_t g_rx_overruns; /* bytes lost: ORE, the ISR came too late */

void uart_rx_irq_init(void);    /* call after uart_init(): empty ring, RXNEIE on, NVIC on */
void USART3_IRQHandler(void);
int uart_getc(void);            /* next byte from the ring, or -1 if none */

/* ---- a line editor ----
 * Collects typed characters into a line, like a tiny shell:
 *
 *   'l' 'e' 'd' 'x' DEL ' ' 'o' 'n' '\r'   ->   "led on"
 *
 * line_add() returns what happened, so the caller knows what to echo:
 *   LINE_ADDED    a printable character (0x20..0x7E) was stored: echo it
 *   LINE_ERASED   backspace (0x08) or DEL (0x7F) removed the last one: echo "\b \b"
 *   LINE_IGNORED  nothing stored: line full (set overflow), backspace on an
 *                 empty line, a non-printable character, or the '\n' of "\r\n"
 *   LINE_DONE     '\r' or '\n' ended the line: text holds it, '\0'-terminated.
 *                 The caller uses it, then calls line_clear() for the next one.
 * Terminals send Enter as "\r", "\n" or "\r\n". A '\n' right after a '\r'
 * belongs to the same Enter, so it must not produce a second, empty line.
 */
#define LINE_MAX 32u

typedef enum {
    LINE_ADDED,
    LINE_ERASED,
    LINE_IGNORED,
    LINE_DONE
} line_result_t;

typedef struct {
    char text[LINE_MAX + 1u];   /* + 1 for the '\0' */
    uint32_t len;
    bool overflow;              /* characters were dropped because the line was full */
    bool last_was_cr;           /* the previous character was '\r' */
} line_t;

void line_init(line_t *line);   /* once, at the start: empty line, last_was_cr = false */
void line_clear(line_t *line);  /* after each LINE_DONE: empty line, but KEEP last_was_cr */
line_result_t line_add(line_t *line, char c);

#endif /* UART_RX_H */
