/*
 * Kata 17 - interrupt priorities. Your code goes here.
 * Read irq_priority.h (the picture and the rules) and README.md.
 *
 * Stuck? Hints for each function: practice/visual/irq-priority.html, "Your turn".
 */
#include "irq_priority.h"

uint8_t prio_to_reg(uint32_t prio)
{
    /* TODO: the priority in the top 4 bits. What about a number above 15? */
    (void)prio;
    return 0;
}

bool may_use_rtos(uint32_t prio)
{
    /* TODO: compare with RTOS_LIMIT. Remember which side is more urgent. */
    (void)prio;
    return false;
}

bool can_run(uint32_t prio, uint32_t running, uint8_t basepri)
{
    /* TODO: more urgent than what runs now, and not held back by basepri. */
    (void)prio;
    (void)running;
    (void)basepri;
    return false;
}

int next_irq(const irq_t *irqs, int n, uint32_t running, uint8_t basepri)
{
    /* TODO: the index of the interrupt that starts now, or -1. */
    (void)irqs;
    (void)n;
    (void)running;
    (void)basepri;
    return -1;
}

int find_wrong_irq(const irq_t *irqs, int n)
{
    /* TODO: the first enabled one that calls FreeRTOS and may not, or -1. */
    (void)irqs;
    (void)n;
    return -1;
}
