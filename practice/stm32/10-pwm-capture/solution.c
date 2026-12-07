/*
 * Project 10 - PWM and input capture. Model solution.
 */
#include "pwm_capture.h"

/* ================= Part 1 and 3: the maths (also builds on the laptop) ================= */

bool pwm_calc(uint32_t timer_hz, uint32_t freq_hz, pwm_timing_t *out)
{
    uint64_t div;
    uint64_t presc;
    uint64_t ticks;

    if (freq_hz == 0u || freq_hz > timer_hz / 2u) {
        return false;
    }

    /* The smallest prescaler that fits the period into PWM_ARR_MAX + 1 ticks. */
    div = (uint64_t)freq_hz * (PWM_ARR_MAX + 1u);
    presc = ((uint64_t)timer_hz + div - 1u) / div;      /* round up */
    if (presc > PWM_PSC_MAX + 1u) {
        return false;                                   /* too slow even with the largest PSC */
    }

    div = (uint64_t)freq_hz * presc;
    ticks = ((uint64_t)timer_hz + div / 2u) / div;      /* round to nearest */

    out->psc = (uint32_t)(presc - 1u);
    out->arr = (uint32_t)(ticks - 1u);
    return true;
}

uint32_t pwm_duty_to_ccr(uint32_t arr, uint32_t duty_percent)
{
    if (duty_percent > 100u) {
        duty_percent = 100u;
    }
    /* (arr + 1) * 100 is at most 65 536 * 100: fits in 32 bits. */
    return ((arr + 1u) * duty_percent + 50u) / 100u;
}

uint32_t capture_extend(uint32_t wraps, bool wrap_pending, uint32_t ccr)
{
    if (wrap_pending && ccr < CAPTURE_HALF_WRAP) {
        wraps = wraps + 1u;     /* the edge came after the wrap: that wrap is part of it */
    }
    return wraps * CAPTURE_WRAP_TICKS + ccr;
}

bool capture_compute(const capture_sample_t *sample, uint32_t now_ms, uint32_t timer_hz,
                     capture_result_t *out)
{
    uint64_t max_ticks = (uint64_t)timer_hz * CAPTURE_TIMEOUT_MS / 1000u;
    uint32_t period = sample->period_ticks;

    out->freq_hz = 0;
    out->duty_permille = 0;

    if (sample->edges < 2u) {
        return false;
    }
    if ((uint32_t)(now_ms - sample->last_edge_ms) > CAPTURE_TIMEOUT_MS) {
        return false;           /* no edge for too long: 0 %, 100 % or no wire */
    }
    if (period == 0u || period > max_ticks || sample->high_ticks > period) {
        return false;
    }

    out->freq_hz = (uint32_t)(((uint64_t)timer_hz + period / 2u) / period);
    out->duty_permille = (uint32_t)(((uint64_t)sample->high_ticks * 1000u + period / 2u) / period);
    return true;
}

#ifndef HOST_TEST
/* ================= Part 2: the registers (board only) ================= */

bool pwm_set(uint32_t freq_hz, uint32_t duty_percent)
{
    pwm_timing_t timing;

    if (!pwm_calc(TIMER_HZ, freq_hz, &timing)) {
        return false;
    }
    /* All three are preloaded: the new values start together at the next wrap. */
    TIM1->PSC = timing.psc;
    TIM1->ARR = timing.arr;
    TIM1->CCR4 = pwm_duty_to_ccr(timing.arr, duty_percent);
    return true;
}

bool pwm_init(uint32_t freq_hz, uint32_t duty_percent)
{
    uint32_t ccmr2;

    TIM1->CR1 = 0;                                  /* stopped while we set it up */
    if (!pwm_set(freq_hz, duty_percent)) {
        return false;
    }

    /* Channel 4: output (CC4S = 00), PWM mode 1 (OC4M = 0110), CCR4 preload on. */
    ccmr2 = TIM1->CCMR2;
    ccmr2 &= ~(TIM_CCMR2_CC4S | TIM_CCMR2_OC4M | TIM_CCMR2_OC4PE);
    ccmr2 |= TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4PE;
    TIM1->CCMR2 = ccmr2;

    TIM1->CR1 = TIM_CR1_ARPE;                       /* ARR preload on */
    TIM1->EGR = TIM_EGR_UG;                         /* load PSC, ARR, CCR4 now */

    TIM1->CCER = (TIM1->CCER & ~TIM_CCER_CC4P) | TIM_CCER_CC4E;    /* active high, pin on */
    TIM1->BDTR |= TIM_BDTR_MOE;                     /* advanced timer: main output enable */
    TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    return true;
}

void capture_init(void)
{
    TIM2->CR1 = 0;
    TIM2->CCER = 0;                                 /* CCxS can be written only with CCxE = 0 */
    TIM2->PSC = 0;                                  /* 64 MHz */
    TIM2->ARR = CAPTURE_WRAP_TICKS - 1u;            /* wrap every 65 536 ticks, like a 16-bit timer */

    /* IC1 and IC2 both from TI1 (PA0). No filter, no input prescaler. */
    TIM2->CCMR1 = TIM_CCMR1_CC1S_0 | TIM_CCMR1_CC2S_1;
    /* IC1 on the rising edge, IC2 on the falling edge. */
    TIM2->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC2P;
    /* Trigger TI1FP1 (00101), slave mode reset (0100): each rising edge restarts CNT at 0. */
    TIM2->SMCR = TIM_SMCR_TS_2 | TIM_SMCR_TS_0 | TIM_SMCR_SMS_2;

    TIM2->CR1 = TIM_CR1_URS;                        /* UIF only on a real wrap */
    TIM2->EGR = TIM_EGR_UG;                         /* load PSC (with URS, no UIF from this) */
    TIM2->SR = 0;                                   /* start with no flags */
    TIM2->DIER = TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 = TIM_CR1_URS | TIM_CR1_CEN;
}
#endif
