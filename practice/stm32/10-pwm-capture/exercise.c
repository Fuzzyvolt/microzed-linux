/*
 * Project 10 - PWM and input capture. Your code goes here.
 * Read pwm_capture.h (registers and pictures) and README.md first.
 *
 * The file has two halves. The maths at the top uses no registers, so
 * "make host" also builds and tests it on the laptop. The registers are
 * below the #ifndef HOST_TEST line.
 */
#include "pwm_capture.h"

/* ================= Part 1 and 3: the maths (also builds on the laptop) ================= */

bool pwm_calc(uint32_t timer_hz, uint32_t freq_hz, pwm_timing_t *out)
{
    /* TODO:
     *   1. refuse (return false) if freq_hz == 0 or freq_hz > timer_hz / 2
     *   2. presc = timer_hz / (freq_hz * (PWM_ARR_MAX + 1)), rounded UP:
     *          div = (uint64_t)freq_hz * (PWM_ARR_MAX + 1)
     *          presc = (timer_hz + div - 1) / div          (in uint64_t)
     *      refuse if presc > PWM_PSC_MAX + 1 (PSC is only 16 bits)
     *   3. ticks = timer_hz / (freq_hz * presc), rounded to NEAREST:
     *          div = (uint64_t)freq_hz * presc
     *          ticks = (timer_hz + div / 2) / div          (in uint64_t)
     *   4. out->psc = presc - 1, out->arr = ticks - 1, return true
     * Why 64 bits? Try timer_hz + div / 2 with timer_hz = 0xFFFFFFFF.
     */
    (void)timer_hz;
    (void)freq_hz;
    (void)out;
    return false;
}

uint32_t pwm_duty_to_ccr(uint32_t arr, uint32_t duty_percent)
{
    /* TODO: limit duty_percent to 100, then
     *       return ((arr + 1) * duty_percent + 50) / 100     (+ 50: round to nearest)
     * Check: 100 % must give arr + 1. Why not arr? (pwm_capture.h, part 1) */
    (void)arr;
    (void)duty_percent;
    return 0;
}

uint32_t capture_extend(uint32_t wraps, bool wrap_pending, uint32_t ccr)
{
    /* TODO:
     *   if a wrap is pending and ccr < CAPTURE_HALF_WRAP: the edge came after
     *   that wrap, so add 1 to wraps
     *   return wraps * CAPTURE_WRAP_TICKS + ccr
     */
    (void)wraps;
    (void)wrap_pending;
    (void)ccr;
    return 0;
}

bool capture_compute(const capture_sample_t *sample, uint32_t now_ms, uint32_t timer_hz,
                     capture_result_t *out)
{
    /* TODO:
     *   1. out->freq_hz = 0, out->duty_permille = 0  (a "no signal" never leaves an old value)
     *   2. return false if:
     *        sample->edges < 2
     *        (uint32_t)(now_ms - sample->last_edge_ms) > CAPTURE_TIMEOUT_MS   (kata 06)
     *        period_ticks == 0
     *        period_ticks > timer_hz * CAPTURE_TIMEOUT_MS / 1000              (in uint64_t)
     *        high_ticks > period_ticks
     *   3. freq_hz       = (timer_hz + period / 2) / period                   (in uint64_t)
     *      duty_permille = (high * 1000 + period / 2) / period                (in uint64_t!)
     *      return true
     */
    (void)sample;
    (void)now_ms;
    (void)timer_hz;
    (void)out;
    return false;
}

#ifndef HOST_TEST
/* ================= Part 2: the registers (board only) ================= */

bool pwm_set(uint32_t freq_hz, uint32_t duty_percent)
{
    /* TODO:
     *   pwm_timing_t timing;
     *   if pwm_calc(TIMER_HZ, freq_hz, &timing) refuses: return false (change nothing)
     *   TIM1->PSC = timing.psc; TIM1->ARR = timing.arr;
     *   TIM1->CCR4 = pwm_duty_to_ccr(timing.arr, duty_percent);
     *   return true
     * (All three are preloaded: they start together at the next wrap.)
     */
    (void)freq_hz;
    (void)duty_percent;
    return false;
}

bool pwm_init(uint32_t freq_hz, uint32_t duty_percent)
{
    /* TODO, on TIM1 (pins_init() has already turned its clock on):
     *   1. TIM1->CR1 = 0 (stopped while you set it up)
     *   2. pwm_set(freq_hz, duty_percent); return false if it refuses
     *   3. TIM1->CCMR2: clear the CC4S, OC4M and OC4PE fields, then set
     *      OC4M = 0110 (TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1) and OC4PE.
     *      Read once, change the copy, write once (kata 05).
     *   4. TIM1->CR1 = TIM_CR1_ARPE
     *   5. TIM1->EGR = TIM_EGR_UG       load PSC, ARR, CCR4 now
     *   6. TIM1->CCER: CC4E on, CC4P off
     *   7. TIM1->BDTR |= TIM_BDTR_MOE   (the classic TIM1 trap: no MOE, no output)
     *   8. TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN
     *   return true
     */
    (void)freq_hz;
    (void)duty_percent;
    return false;
}

void capture_init(void)
{
    /* TODO, on TIM2 (pins_init() has already turned its clock on):
     *   1. TIM2->CR1 = 0; TIM2->CCER = 0     (CCxS can be written only while CCxE = 0)
     *   2. TIM2->PSC = 0; TIM2->ARR = CAPTURE_WRAP_TICKS - 1
     *   3. TIM2->CCMR1: CC1S = 01 (TIM_CCMR1_CC1S_0), CC2S = 10 (TIM_CCMR1_CC2S_1)
     *   4. TIM2->CCER: CC1E | CC2E | CC2P     (IC1 rising, IC2 falling)
     *   5. TIM2->SMCR: TS = 00101 (TIM_SMCR_TS_2 | TIM_SMCR_TS_0),
     *                  SMS = 0100 (TIM_SMCR_SMS_2): reset mode
     *   6. TIM2->CR1 = TIM_CR1_URS; TIM2->EGR = TIM_EGR_UG; TIM2->SR = 0
     *   7. TIM2->DIER = TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_UIE
     *   8. NVIC_EnableIRQ(TIM2_IRQn)
     *   9. TIM2->CR1 = TIM_CR1_URS | TIM_CR1_CEN
     */
}
#endif
