/*
 * fake_hw.h - a pretend interrupt controller and 64-bit timer, so kata 12
 * runs on a PC. Given: do not change.
 *
 * The "interrupt" is a real one, as far as a Linux program can have one:
 * a POSIX signal (SIGALRM) from a timer that fires every few microseconds.
 * The kernel stops the main program between any two instructions to run
 * the signal handler, exactly like a CPU stops the main loop for an ISR.
 *
 *   on a microcontroller              here
 *   ISR                               SIGALRM handler (calls stats_isr)
 *   disable interrupts (cpsid i)      block SIGALRM (sigprocmask)
 *   pending interrupt                 pending signal, delivered on unblock
 */
#ifndef FAKE_HW_H
#define FAKE_HW_H

#include <stdbool.h>
#include <stdint.h>

/* ---- interrupt control: your code calls these ---- */

/*
 * Turn interrupts off and return what they were before:
 * 1 = they were on, 0 = they were already off. Like the CMSIS idiom
 *     uint32_t primask = __get_PRIMASK(); __disable_irq();
 * or Linux's local_irq_save(flags).
 */
uint32_t irq_save(void);

/* Put interrupts back the way irq_save() found them. */
void irq_restore(uint32_t state);

/* Unconditional versions. Fine at the top level, wrong when nested. */
void irq_disable(void);
void irq_enable(void);

/* ---- 64-bit global timer as two 32-bit registers: your code calls these ---- */

uint32_t gtimer_read_lo(void);      /* bits 31..0  (GTIMER_COUNTER0 on the Zynq) */
uint32_t gtimer_read_hi(void);      /* bits 63..32 (GTIMER_COUNTER1) */

/* ---- test controls (only the tests call these) ---- */

/* The ISR body: add one sample to g_stats. The signal handler calls it. */
void stats_isr(uint32_t sample);

/* Start / stop the fake interrupt, every period_us microseconds. */
void fake_irq_start(unsigned int period_us);
void fake_irq_stop(void);

/* True if interrupts are on right now. */
bool fake_irq_enabled(void);

/* How many times the ISR ran, and the sum of the samples it added. */
uint32_t fake_isr_calls(void);
uint32_t fake_isr_sum(void);

/*
 * Set the timer to 'value'. After every register read (LO or HI) it moves
 * forward by 'step' ticks, as if time passed between two instructions.
 */
void fake_gtimer_set(uint64_t value, uint32_t step);
uint64_t fake_gtimer_now(void);

#endif /* FAKE_HW_H */
