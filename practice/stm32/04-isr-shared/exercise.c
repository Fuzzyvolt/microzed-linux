/*
 * Project 04 - data shared with an interrupt, on the real chip.
 * Your code goes here. Read isr_shared.h and README.md first.
 */
#include "isr_shared.h"

void stats_take(stats_t *out)
{
    /* TODO:
     *   primask = __get_PRIMASK(); __disable_irq();
     *   copy count, sum, max into *out; set the three fields of g_stats to 0
     *   __set_PRIMASK(primask);
     */
    out->count = 0;
    out->sum = 0;
    out->max = 0;
}

uint64_t time64_us(void)
{
    /* TODO:
     *   primask = __get_PRIMASK(); __disable_irq();
     *   wraps = g_tim2_wraps;  cnt = TIM2->CNT;
     *   if TIM2->SR has TIM_SR_UIF:     a wrap the ISR hasn't counted yet
     *       cnt = TIM2->CNT;            read again: now surely after the wrap
     *       wraps = wraps + 1;
     *   __set_PRIMASK(primask);
     *   return wraps in bits 63..16, cnt in bits 15..0   (cast before shifting!)
     * Don't clear UIF here: that is the ISR's job.
     */
    return 0;
}
