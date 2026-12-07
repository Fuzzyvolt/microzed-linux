/*
 * Project 03 - UART receive interrupt, ring buffer, line editor.
 * Your code goes here. Read uart_rx.h and README.md first.
 */
#include "uart_rx.h"

/* ---------------- ring buffer (kata 01) ---------------- */

void rb_init(rx_buffer_t *rb)
{
    /* TODO: empty: head = tail = 0 */
    (void)rb;
}

bool rb_put(rx_buffer_t *rb, uint8_t byte)
{
    /* TODO (kata 01): next = (head + 1) % RX_SIZE; full if next == tail;
     *       store the byte at head FIRST, then publish head = next. */
    (void)rb;
    (void)byte;
    return false;
}

bool rb_get(rx_buffer_t *rb, uint8_t *out)
{
    /* TODO (kata 01): empty if head == tail; *out = data[tail]; tail = next. */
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
    /* TODO:
     *   rb_init(&g_rx), both counters = 0
     *   USART3->CR1 |= USART_CR1_RXNEIE_RXFNEIE
     *   NVIC_EnableIRQ(USART3_IRQn)
     */
}

void USART3_IRQHandler(void)
{
    /* TODO:
     *   if ISR has ORE: count it in g_rx_overruns, clear it (ICR = USART_ICR_ORECF)
     *   while ISR has RXNE:
     *       byte = (uint8_t)USART3->RDR        (reading clears RXNE)
     *       if rb_put fails: count it in g_rx_dropped
     * Forgetting to clear ORE: the interrupt fires again at once, forever.
     */
}

int uart_getc(void)
{
    /* TODO: if rb_get(&g_rx, &byte) gives a byte, return it, else -1 */
    return -1;
}

/* ---------------- line editor ---------------- */

void line_init(line_t *line)
{
    /* TODO: line_clear(line), and last_was_cr = false */
    (void)line;
}

void line_clear(line_t *line)
{
    /* TODO: len = 0, text[0] = '\0', overflow = false. Leave last_was_cr alone. */
    (void)line;
}

line_result_t line_add(line_t *line, char c)
{
    /* TODO, in this order:
     *   was_cr = line->last_was_cr;  line->last_was_cr = (c == '\r')
     *   '\n' right after '\r'         -> IGNORED (same Enter)
     *   '\r' or '\n'                  -> text[len] = '\0'; DONE
     *   0x08 or 0x7F (backspace/DEL)  -> remove the last char: ERASED, or IGNORED if empty
     *   not 0x20..0x7E                -> IGNORED
     *   line full (len == LINE_MAX)   -> overflow = true; IGNORED
     *   otherwise                     -> text[len++] = c; text[len] = '\0'; ADDED
     */
    (void)line;
    (void)c;
    return LINE_IGNORED;
}
