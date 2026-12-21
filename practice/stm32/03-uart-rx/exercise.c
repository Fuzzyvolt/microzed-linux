/*
 * Project 03 - UART receive interrupt, ring buffer, line editor.
 * Your code goes here. Read uart_rx.h and README.md first.
 *
 * Stuck? Hints for each function: practice/visual/uart-rx.html, "Your turn".
 */
#include "uart_rx.h"

/* ---------------- ring buffer (kata 01) ---------------- */

void rb_init(rx_buffer_t *rb)
{
    /* TODO: your kata 01 code. */
    (void)rb;
}

bool rb_put(rx_buffer_t *rb, uint8_t byte)
{
    /* TODO: your kata 01 code, with RX_SIZE slots. */
    (void)rb;
    (void)byte;
    return false;
}

bool rb_get(rx_buffer_t *rb, uint8_t *out)
{
    /* TODO: your kata 01 code. */
    (void)rb;
    (void)out;
    return false;
}

/* ---------------- the receive interrupt ---------------- */

rx_buffer_t g_rx;
volatile uint32_t g_rx_dropped;
volatile uint32_t g_rx_overruns;

void uart_rx_irq_init(void)
{
    /* TODO: empty ring, counters at 0, and the interrupt switched on.
     *       It has to be enabled in two places. The USART is already running:
     *       don't lose its other settings. */
}

void USART3_IRQHandler(void)
{
    /* TODO: move every waiting byte into the ring. Count the bytes the ring
     *       refuses (g_rx_dropped) and the overruns (g_rx_overruns).
     *       What brings the CPU straight back here if you forget it? */
}

int uart_getc(void)
{
    /* TODO: the next byte, or -1 if there is none. */
    return -1;
}

/* ---------------- line editor ---------------- */

void line_init(line_t *line)
{
    /* TODO: an empty line, before the first character ever. */
    (void)line;
}

void line_clear(line_t *line)
{
    /* TODO: ready for the next line. Leave last_was_cr alone: why? */
    (void)line;
}

line_result_t line_add(line_t *line, char c)
{
    /* TODO: the rules are with line_result_t in uart_rx.h. text must stay
     *       '\0'-terminated, and a character that isn't printable must not
     *       set overflow. */
    (void)line;
    (void)c;
    return LINE_IGNORED;
}
