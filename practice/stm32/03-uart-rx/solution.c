/*
 * Project 03 - model solution. Compare with your exercise.c after you finish.
 */
#include "uart_rx.h"

/* ---------------- ring buffer (kata 01) ---------------- */

void rb_init(rx_buffer_t *rb)
{
    rb->head = 0;
    rb->tail = 0;
}

bool rb_put(rx_buffer_t *rb, uint8_t byte)
{
    uint32_t head = rb->head;
    uint32_t next = (head + 1u) % RX_SIZE;

    if (next == rb->tail) {
        return false;
    }
    rb->data[head] = byte;
    rb->head = next;
    return true;
}

bool rb_get(rx_buffer_t *rb, uint8_t *out)
{
    uint32_t tail = rb->tail;

    if (tail == rb->head) {
        return false;
    }
    *out = rb->data[tail];
    rb->tail = (tail + 1u) % RX_SIZE;
    return true;
}

/* ---------------- the receive interrupt ---------------- */

rx_buffer_t g_rx;
volatile uint32_t g_rx_dropped;
volatile uint32_t g_rx_overruns;

void uart_rx_irq_init(void)
{
    rb_init(&g_rx);
    g_rx_dropped = 0;
    g_rx_overruns = 0;
    USART3->CR1 |= USART_CR1_RXNEIE_RXFNEIE;
    NVIC_EnableIRQ(USART3_IRQn);
}

void USART3_IRQHandler(void)
{
    if ((USART3->ISR & USART_ISR_ORE) != 0u) {
        g_rx_overruns = g_rx_overruns + 1u;
        USART3->ICR = USART_ICR_ORECF;
    }
    while ((USART3->ISR & USART_ISR_RXNE_RXFNE) != 0u) {
        uint8_t byte = (uint8_t)USART3->RDR;

        if (!rb_put(&g_rx, byte)) {
            g_rx_dropped = g_rx_dropped + 1u;
        }
    }
}

int uart_getc(void)
{
    uint8_t byte;

    if (rb_get(&g_rx, &byte)) {
        return byte;
    }
    return -1;
}

/* ---------------- line editor ---------------- */

void line_init(line_t *line)
{
    line_clear(line);
    line->last_was_cr = false;
}

void line_clear(line_t *line)
{
    line->len = 0;
    line->text[0] = '\0';
    line->overflow = false;
}

line_result_t line_add(line_t *line, char c)
{
    bool was_cr = line->last_was_cr;

    line->last_was_cr = (c == '\r');

    if (c == '\n' && was_cr) {
        return LINE_IGNORED;
    }
    if (c == '\r' || c == '\n') {
        line->text[line->len] = '\0';
        return LINE_DONE;
    }
    if (c == '\b' || c == 0x7F) {
        if (line->len == 0u) {
            return LINE_IGNORED;
        }
        line->len--;
        line->text[line->len] = '\0';
        return LINE_ERASED;
    }
    if (c < 0x20 || c > 0x7E) {
        return LINE_IGNORED;
    }
    if (line->len == LINE_MAX) {
        line->overflow = true;
        return LINE_IGNORED;
    }
    line->text[line->len] = c;
    line->len++;
    line->text[line->len] = '\0';
    return LINE_ADDED;
}
