/*
 * Kata 17 - interrupt priorities. The model solution.
 */
#include "irq_priority.h"

uint8_t prio_to_reg(uint32_t prio)
{
    if (prio > LOWEST_PRIO) {
        prio = LOWEST_PRIO;     /* 16 << 4 would become 0: the MOST urgent */
    }
    return (uint8_t)(prio << 4);
}

bool may_use_rtos(uint32_t prio)
{
    return prio >= RTOS_LIMIT;
}

bool can_run(uint32_t prio, uint32_t running, uint8_t basepri)
{
    if (prio >= running) {
        return false;           /* the same priority has to wait as well */
    }
    if (basepri == 0u) {
        return true;            /* 0 means no limit, not "block everything" */
    }
    return prio_to_reg(prio) < basepri;
}

int next_irq(const irq_t *irqs, int n, uint32_t running, uint8_t basepri)
{
    int best = -1;

    for (int i = 0; i < n; i++) {
        if (!irqs[i].enabled || !irqs[i].pending) {
            continue;
        }
        if (!can_run(irqs[i].prio, running, basepri)) {
            continue;
        }
        if (best < 0 || irqs[i].prio < irqs[best].prio) {
            best = i;           /* "<", so the lower index wins a tie */
        }
    }
    return best;
}

int find_wrong_irq(const irq_t *irqs, int n)
{
    for (int i = 0; i < n; i++) {
        if (irqs[i].enabled && irqs[i].uses_rtos && !may_use_rtos(irqs[i].prio)) {
            return i;
        }
    }
    return -1;
}
