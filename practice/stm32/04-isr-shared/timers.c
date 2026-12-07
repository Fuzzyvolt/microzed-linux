/*
 * timers.c - the two interrupts of project 04, and the "wrong" versions to
 * compare with yours. Given: do not change.
 */
#include "isr_shared.h"

stats_t g_stats;
volatile uint32_t g_tim2_wraps;
static volatile uint32_t g_isr_calls;

void timers_init(void)
{
    RCC->APB1LENR |= RCC_APB1LENR_TIM2EN | RCC_APB1LENR_TIM6EN;
    (void)RCC->APB1LENR;

    /* TIM2: 64 MHz / (63 + 1) = 1 MHz, so CNT counts microseconds. TIM2 is
     * a 32-bit timer; ARR = 0xFFFF makes it wrap every 65.536 ms on purpose,
     * so the wrap race happens often enough to see. */
    TIM2->CR1 = 0;
    TIM2->PSC = (PCLK1_HZ / 1000000u) - 1u;
    TIM2->ARR = 0xFFFFu;
    TIM2->EGR = TIM_EGR_UG;             /* load PSC now (it is buffered)... */
    TIM2->SR = ~TIM_SR_UIF;             /* ...which also set UIF: clear it */
    TIM2->DIER = TIM_DIER_UIE;
    g_tim2_wraps = 0;

    /* TIM6: 64 MHz / 3200 = 20 kHz. */
    TIM6->CR1 = 0;
    TIM6->PSC = 0;
    TIM6->ARR = (PCLK1_HZ / SAMPLE_RATE_HZ) - 1u;
    TIM6->EGR = TIM_EGR_UG;
    TIM6->SR = ~TIM_SR_UIF;
    TIM6->DIER = TIM_DIER_UIE;

    NVIC_EnableIRQ(TIM2_IRQn);
    NVIC_EnableIRQ(TIM6_DAC_IRQn);
    TIM2->CR1 = TIM_CR1_CEN;
    TIM6->CR1 = TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0u) {
        TIM2->SR = ~TIM_SR_UIF;         /* clear first: a late clear can re-trigger the IRQ */
        g_tim2_wraps = g_tim2_wraps + 1u;
    }
}

void TIM6_DAC_IRQHandler(void)
{
    TIM6->SR = ~TIM_SR_UIF;
    g_stats.count = g_stats.count + 1u;
    g_stats.sum = g_stats.sum + SAMPLE_VALUE;
    if (SAMPLE_VALUE > g_stats.max) {
        g_stats.max = SAMPLE_VALUE;
    }
    g_isr_calls = g_isr_calls + 1u;
}

uint32_t isr_calls(void)
{
    return g_isr_calls;
}

void stats_take_unprotected(stats_t *out)
{
    out->count = g_stats.count;
    out->sum = g_stats.sum;
    out->max = g_stats.max;
    g_stats.count = 0;
    g_stats.sum = 0;
    g_stats.max = 0;
}

uint64_t time64_naive(void)
{
    uint32_t wraps = g_tim2_wraps;
    uint32_t cnt = TIM2->CNT;

    return ((uint64_t)wraps << 16) | cnt;
}

uint64_t time64_hilohi(void)
{
    uint32_t wraps;
    uint32_t cnt;
    uint32_t wraps2;

    do {
        wraps = g_tim2_wraps;
        cnt = TIM2->CNT;
        wraps2 = g_tim2_wraps;
    } while (wraps != wraps2);
    return ((uint64_t)wraps << 16) | cnt;
}
