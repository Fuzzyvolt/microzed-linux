/*
 * timers.c - project 10: the pins, and the capture interrupt that counts
 * wraps. Given: do not change. Read it: it uses your capture_extend().
 */
#include "pwm_capture.h"

/* Written by the interrupt only. */
static volatile uint32_t s_wraps;           /* wraps since the last rising edge */
static volatile uint32_t s_high_now;        /* high time of the period in progress */
static volatile uint32_t s_period_ticks;    /* the last complete period... */
static volatile uint32_t s_high_ticks;      /* ...and its high time */
static volatile uint32_t s_edges;
static volatile uint32_t s_last_edge_ms;

void pins_init(void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;
    RCC->APB1LENR |= RCC_APB1LENR_TIM2EN;
    (void)RCC->APB1LENR;

    /* PE14 = D5: TIM1_CH4 is alternate function 1 (DS13313, "Port E
     * alternate functions"). Pins 8..15 are in AFR[1], 4 bits each.
     * AFR first, then MODER = 10 (alternate function). */
    GPIOE->AFR[1] = (GPIOE->AFR[1] & ~(0xFuL << ((PWM_PIN - 8u) * 4u))) | (1uL << ((PWM_PIN - 8u) * 4u));
    GPIOE->MODER = (GPIOE->MODER & ~(3uL << (PWM_PIN * 2u))) | (2uL << (PWM_PIN * 2u));

    /* PA0 = D3: TIM2_CH1 is alternate function 1. Pull-down on, so with no
     * wire D3 reads LOW and the capture sees no edges, not noise. */
    GPIOA->AFR[0] = (GPIOA->AFR[0] & ~(0xFuL << (CAPTURE_PIN * 4u))) | (1uL << (CAPTURE_PIN * 4u));
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(3uL << (CAPTURE_PIN * 2u))) | (2uL << (CAPTURE_PIN * 2u));
    GPIOA->MODER = (GPIOA->MODER & ~(3uL << (CAPTURE_PIN * 2u))) | (2uL << (CAPTURE_PIN * 2u));
}

/*
 * One interrupt for three events: a wrap (UIF), a rising edge (CC1IF) and
 * a falling edge (CC2IF). Any mix of them can be pending at once, so each
 * capture asks capture_extend() whether a pending wrap came before it.
 */
void TIM2_IRQHandler(void)
{
    uint32_t sr = TIM2->SR;
    bool wrapped = (sr & TIM_SR_UIF) != 0u;

    if (wrapped) {
        TIM2->SR = ~TIM_SR_UIF;                 /* clear UIF only (the bits are "write 0 to clear") */
    }

    if ((sr & TIM_SR_CC2IF) != 0u) {            /* falling edge: the high time is over */
        s_high_now = capture_extend(s_wraps, wrapped, TIM2->CCR2);  /* reading CCR2 clears CC2IF */
        led_set(LED_GREEN, false);
    }

    if ((sr & TIM_SR_CC1IF) != 0u) {            /* rising edge: a period is over, CNT restarts at 0 */
        s_period_ticks = capture_extend(s_wraps, wrapped, TIM2->CCR1);  /* clears CC1IF */
        s_high_ticks = s_high_now;
        s_edges = s_edges + 1u;
        s_last_edge_ms = tick_ms();
        s_wraps = 0;
        /* A wrap pending together with a rising edge belonged to the period
         * that just ended: after the reset, CNT needs 1 ms to wrap again. */
        wrapped = false;
        led_set(LED_GREEN, true);
    }

    if (wrapped && s_wraps < CAPTURE_WRAPS_MAX) {
        s_wraps = s_wraps + 1u;                 /* stops at the maximum while there are no edges */
    }
}

void capture_snapshot(capture_sample_t *out)
{
    uint32_t primask = __get_PRIMASK();         /* project 04: copy with no interrupt in between */

    __disable_irq();
    out->period_ticks = s_period_ticks;
    out->high_ticks = s_high_ticks;
    out->edges = s_edges;
    out->last_edge_ms = s_last_edge_ms;
    __set_PRIMASK(primask);
}

bool capture_read(capture_result_t *out)
{
    capture_sample_t sample;

    capture_snapshot(&sample);
    /* tick_ms() AFTER the snapshot: read before it, an edge in between would
     * make last_edge_ms newer than now, and the age would be 49 days. */
    return capture_compute(&sample, tick_ms(), TIMER_HZ, out);
}

uint32_t capture_edges(void)
{
    return s_edges;
}
