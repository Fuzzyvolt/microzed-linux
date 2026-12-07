/*
 * isr_shared.h - project 04: kata 12 on the real chip.
 * Do not change this file; write exercise.c.
 *
 * Two interrupts run all the time (timers.c, given):
 *   TIM6  20 000 times a second: adds a sample (always 3) to g_stats
 *   TIM2  counts microseconds in a 16-bit register, CNT = 0..65535, and
 *         interrupts on every wrap (every 65.536 ms): g_tim2_wraps++
 *
 * ------------------------------------------------------------------------
 * Part 1: stats_take(), a critical section with PRIMASK.
 *
 * Copy g_stats into *out and reset it to zero, with no interrupt in between
 * (kata 12, part 1). On a Cortex-M, interrupts are switched off and on with
 * the PRIMASK register (CMSIS functions, cmsis_gcc.h):
 *
 *   uint32_t primask = __get_PRIMASK();   1 = interrupts were already off
 *   __disable_irq();                      cpsid i
 *   ... copy and reset ...
 *   __set_PRIMASK(primask);               back to what it was
 *
 * NOT __enable_irq() at the end: if the caller had interrupts off (a nested
 * critical section), that would switch them on in the middle of its work.
 *
 * ------------------------------------------------------------------------
 * Part 2: time64_us(), 64-bit microseconds from a 16-bit timer.
 *
 *   time = g_tim2_wraps * 65536 + TIM2->CNT        (wraps in bits 63..16)
 *
 * The catch: when CNT wraps from 65535 to 0, the interrupt that adds 1 to
 * g_tim2_wraps runs a little LATER. A read in between sees the new, small
 * CNT with the old wraps: time jumps back by 65 ms.
 *
 *   CNT:          65534  65535  0      1      2
 *   UIF flag:                    set ---------> cleared by the ISR
 *   g_tim2_wraps: 7      7      7      7      8      <- the ISR ran here
 *                                ^^^^^^^^^^^ danger: CNT new, wraps old
 *
 * The fix: with interrupts off (the ISR can't change wraps now), read
 * wraps and CNT, then look at TIM2->SR's UIF flag. If it is set, a wrap
 * happened that wraps doesn't count yet: read CNT again (now surely after
 * the wrap) and use wraps + 1.
 *
 * Kata 12's "read HI, LO, HI again" was for a counter whose HI half is
 * hardware. Here HI is software, updated late, which is why the flag is
 * needed. main.c measures both methods on your board.
 */
#ifndef ISR_SHARED_H
#define ISR_SHARED_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

typedef struct {
    volatile uint32_t count;
    volatile uint32_t sum;
    volatile uint32_t max;
} stats_t;

extern stats_t g_stats;                 /* written by the TIM6 interrupt */
extern volatile uint32_t g_tim2_wraps;  /* written by the TIM2 interrupt */

void stats_take(stats_t *out);          /* part 1 */
uint64_t time64_us(void);               /* part 2 */

/* ---- timers.c, given ---- */
#define SAMPLE_VALUE 3u
#define SAMPLE_RATE_HZ 20000u

void timers_init(void);                 /* start TIM2 (1 MHz, 16-bit) and TIM6 (20 kHz) */
uint32_t isr_calls(void);               /* how many samples TIM6 has added in total */
void stats_take_unprotected(stats_t *out);  /* part 1 WITHOUT a critical section, to compare */
uint64_t time64_naive(void);            /* wraps, then CNT: no protection at all */
uint64_t time64_hilohi(void);           /* kata 12's method: wraps, CNT, wraps again */

#endif /* ISR_SHARED_H */
