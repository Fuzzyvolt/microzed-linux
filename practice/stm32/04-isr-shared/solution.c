/*
 * Project 04 - model solution. Compare with your exercise.c after you finish.
 */
#include "isr_shared.h"

void stats_take(stats_t *out)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    out->count = g_stats.count;
    out->sum = g_stats.sum;
    out->max = g_stats.max;
    g_stats.count = 0;
    g_stats.sum = 0;
    g_stats.max = 0;
    __set_PRIMASK(primask);
}

uint64_t time64_us(void)
{
    uint32_t primask = __get_PRIMASK();
    uint32_t wraps;
    uint32_t cnt;

    __disable_irq();
    wraps = g_tim2_wraps;
    cnt = TIM2->CNT;
    if ((TIM2->SR & TIM_SR_UIF) != 0u) {
        cnt = TIM2->CNT;
        wraps = wraps + 1u;
    }
    __set_PRIMASK(primask);

    return ((uint64_t)wraps << 16) | cnt;
}
