/*
 * irq_priority.h - which interrupt runs, and which one may call FreeRTOS.
 * Do not change this file; write exercise.c.
 *
 * On an STM32 every interrupt has a priority from 0 to 15.
 * A LOW number is MORE urgent. (FreeRTOS tasks are the other way round.)
 *
 *    0  1  2  3  4 | 5  6  7  8  9 10 11 12 13 14 15
 *    never wait    | wait while FreeRTOS is busy
 *    may NOT call  | may call the ...FromISR functions
 *    FreeRTOS      |
 *                  ^ RTOS_LIMIT
 *
 * The chip keeps a priority in the TOP 4 bits of a byte, so 5 is stored as 0x50:
 *
 *    bit   7  6  5  4  3  2  1  0
 *          0  1  0  1  -  -  -  -      5 -> 0x50
 *
 * BASEPRI is a register of the CPU that holds a priority in the same form.
 * While it's 0x50, interrupts with priority 5 to 15 have to wait. 0 means:
 * no limit. FreeRTOS uses it to protect its own data for a short moment.
 */
#ifndef IRQ_PRIORITY_H
#define IRQ_PRIORITY_H

#include <stdbool.h>
#include <stdint.h>

#define LOWEST_PRIO  15u    /* the least urgent priority there is */
#define RTOS_LIMIT    5u    /* the most urgent one that may call FreeRTOS */
#define NOBODY       16u    /* "running" when no interrupt runs: main or a task */

typedef struct {
    const char *name;
    uint32_t prio;          /* 0 to 15 */
    bool enabled;           /* switched on in the NVIC */
    bool pending;           /* has arrived, and waits to run */
    bool uses_rtos;         /* its handler calls a ...FromISR function */
} irq_t;

/* The byte that the chip stores for this priority.
 * A number above 15 doesn't fit: store 15 instead. */
uint8_t prio_to_reg(uint32_t prio);

/* May the handler of an interrupt with this priority call FreeRTOS? */
bool may_use_rtos(uint32_t prio);

/* May an interrupt with this priority run right now?
 *   running: the priority of the handler that runs now, or NOBODY
 *   basepri: the value in BASEPRI, in the form of the register (0x50, not 5)
 * It must be MORE urgent than the running one. The same is not enough. */
bool can_run(uint32_t prio, uint32_t running, uint8_t basepri);

/* Which interrupt does the chip start now? Returns its index, or -1 for none.
 * Only one that is enabled, pending and can_run. The most urgent one wins.
 * Two with the same priority: the one with the lower index. */
int next_irq(const irq_t *irqs, int n, uint32_t running, uint8_t basepri);

/* A check for the start of a program: the index of the first interrupt that is
 * enabled and calls FreeRTOS, but has a priority that isn't allowed to.
 * -1 if all is well. */
int find_wrong_irq(const irq_t *irqs, int n);

#endif /* IRQ_PRIORITY_H */
