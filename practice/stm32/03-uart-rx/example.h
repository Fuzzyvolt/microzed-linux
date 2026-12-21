/*
 * example.h - a pretend chip, so example.c can run on the laptop. Given.
 *
 * On the laptop USART2 is a plain struct with ST's register names, and
 * other_work() plays the hardware: each call, the next character of "$47*"
 * arrives. If the interrupt is enabled in both places, the handler is called.
 * On the real chip nobody calls the handler: the hardware does.
 */
#ifndef EXAMPLE_H
#define EXAMPLE_H

void USART2_IRQHandler(void);   /* in example.c */

#ifdef __arm__
/* ---- the real chip: ST's registers ---- */
#include "stm32h7xx.h"

static inline void other_work(void) { }

#else
/* ---- the pretend chip ---- */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* The same bits as in ST's stm32h735xx.h. */
#define USART_CR1_UE              (1u << 0)
#define USART_CR1_RE              (1u << 2)
#define USART_CR1_RXNEIE_RXFNEIE  (1u << 5)
#define USART_ISR_ORE             (1u << 3)
#define USART_ISR_RXNE_RXFNE      (1u << 5)

typedef enum { USART2_IRQn = 38 } IRQn_Type;

typedef struct {
    uint32_t CR1;
    uint32_t BRR;
    uint32_t ISR;
    uint32_t rdr[1];
} USART_TypeDef;

static USART_TypeDef pretend_usart2;
static int pretend_nvic_on;
#define USART2 (&pretend_usart2)

/* Reading RDR clears RXNE, like on the real chip. A plain variable can't do
 * that, so RDR is really rdr[0], where a function that clears RXNE gives the 0. */
static inline int pretend_read(void)
{
    USART2->ISR &= ~USART_ISR_RXNE_RXFNE;
    return 0;
}
#define RDR rdr[pretend_read()]

static inline void NVIC_EnableIRQ(IRQn_Type irq)
{
    pretend_nvic_on = (irq == USART2_IRQn);
}

static inline void pretend_stop(const char *why)
{
    printf("pretend chip: %s\n", why);
    exit(1);
}

/* One round of whatever else the main loop does. One byte arrives meanwhile. */
static inline void other_work(void)
{
    static const char wire[] = "$47*";
    static int next;
    int calls = 0;

    if (wire[next] == '\0') {
        pretend_stop("all bytes were sent, but main never saw the '*'");
    }
    if ((USART2->CR1 & USART_CR1_UE) && (USART2->CR1 & USART_CR1_RE)) {
        if (USART2->ISR & USART_ISR_RXNE_RXFNE) {
            USART2->ISR |= USART_ISR_ORE;       /* RDR is still full: this byte is lost */
        } else {
            USART2->rdr[0] = (uint8_t)wire[next];
            USART2->ISR |= USART_ISR_RXNE_RXFNE;
        }
    }
    next++;

    /* As long as a flag is up, the interrupt comes back. */
    while ((USART2->ISR & (USART_ISR_RXNE_RXFNE | USART_ISR_ORE))
           && (USART2->CR1 & USART_CR1_RXNEIE_RXFNEIE) && pretend_nvic_on) {
        USART2_IRQHandler();
        calls++;
        if (calls == 1000) {
            pretend_stop("the handler ran 1000 times, main never gets a turn");
        }
    }
}

#endif /* __arm__ */
#endif /* EXAMPLE_H */
