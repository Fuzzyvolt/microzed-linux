/*
 * cycles.h - the Cortex-M7 cycle counter (DWT->CYCCNT). Given.
 *
 * A 32-bit counter that goes up by one every CPU clock (64 MHz here), with
 * no interrupt involved. The self-checks use it as an independent clock to
 * time your SysTick code, and project 04 to measure. It wraps every 67 s.
 */
#ifndef CYCLES_H
#define CYCLES_H

#include <stdint.h>

#include "stm32h7xx.h"

static inline void cycles_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;     /* turn on the trace/debug blocks */
    DWT->LAR = 0xC5ACCE55u;                             /* unlock DWT (needed on the Cortex-M7) */
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static inline uint32_t cycles_now(void)
{
    return DWT->CYCCNT;
}

/* Busy-wait without SysTick: also works with interrupts off or in a fault handler. */
static inline void cycles_wait(uint32_t cycles)
{
    uint32_t start = cycles_now();

    while ((uint32_t)(cycles_now() - start) < cycles) {
    }
}

#endif /* CYCLES_H */
