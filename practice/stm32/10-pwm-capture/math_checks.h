/*
 * math_checks.h - project 10: the checks of the maths (parts 1 and 3).
 * Given: do not change.
 *
 * Included by main.c (on the board, printing with hwcheck.h) and by
 * host_test.c (on the laptop, printing with printf). The same checks run in
 * both places: the maths is plain C with no registers.
 *
 * Needs, before it is included: hw_section, hw_pass, hw_fail,
 * hw_check_true, hw_check_dec, uart_puts, uart_put_u32.
 */
#ifndef MATH_CHECKS_H
#define MATH_CHECKS_H

#include "pwm_capture.h"

static inline void mc_put_timing(uint32_t psc, uint32_t arr)
{
    uart_puts("PSC ");
    uart_put_u32(psc);
    uart_puts(", ARR ");
    uart_put_u32(arr);
}

/* pwm_calc gives psc and arr, or refuses (expect_ok false). */
static inline void mc_check_calc(const char *what, uint32_t timer_hz, uint32_t freq_hz,
                                 bool expect_ok, uint32_t psc, uint32_t arr)
{
    pwm_timing_t timing = { 12345u, 12345u };
    bool ok = pwm_calc(timer_hz, freq_hz, &timing);

    if (ok == expect_ok && (!ok || (timing.psc == psc && timing.arr == arr))) {
        hw_pass(what);
        return;
    }
    hw_fail(what);
    if (!expect_ok) {
        uart_puts("expected false (refused), got true with ");
        mc_put_timing(timing.psc, timing.arr);
    } else if (!ok) {
        uart_puts("expected ");
        mc_put_timing(psc, arr);
        uart_puts(", got false (refused)");
    } else {
        uart_puts("expected ");
        mc_put_timing(psc, arr);
        uart_puts(", got ");
        mc_put_timing(timing.psc, timing.arr);
    }
    uart_puts("\n");
}

/* capture_compute gives freq and duty, or "no signal" (expect_ok false, and *out all zeros). */
static inline void mc_check_compute(const char *what, capture_sample_t sample, uint32_t now_ms,
                                    bool expect_ok, uint32_t freq_hz, uint32_t duty_permille)
{
    capture_result_t result = { 1234u, 567u };      /* an "old" value that must not survive */
    bool ok = capture_compute(&sample, now_ms, TIMER_HZ, &result);

    if (!expect_ok) {
        freq_hz = 0;
        duty_permille = 0;
    }
    if (ok == expect_ok && result.freq_hz == freq_hz && result.duty_permille == duty_permille) {
        hw_pass(what);
        return;
    }
    hw_fail(what);
    uart_puts("expected ");
    uart_puts(expect_ok ? "true, " : "false (no signal), ");
    uart_put_u32(freq_hz);
    uart_puts(" Hz, ");
    uart_put_u32(duty_permille);
    uart_puts(" per mille; got ");
    uart_puts(ok ? "true, " : "false, ");
    uart_put_u32(result.freq_hz);
    uart_puts(" Hz, ");
    uart_put_u32(result.duty_permille);
    uart_puts(" per mille\n");
}

static inline capture_sample_t mc_sample(uint32_t period, uint32_t high, uint32_t edges, uint32_t last_ms)
{
    capture_sample_t sample;

    sample.period_ticks = period;
    sample.high_ticks = high;
    sample.edges = edges;
    sample.last_edge_ms = last_ms;
    return sample;
}

static inline void math_checks_run(void)
{
    hw_section("pwm_calc: PSC and ARR for a frequency (64 MHz timer clock)");
    mc_check_calc("1 kHz: PSC 0, ARR 63999", TIMER_HZ, 1000u, true, 0u, 63999u);
    mc_check_calc("10 kHz: PSC 0, ARR 6399", TIMER_HZ, 10000u, true, 0u, 6399u);
    mc_check_calc("100 Hz: 640 000 ticks don't fit 16 bits: PSC 9, ARR 63999", TIMER_HZ, 100u, true, 9u, 63999u);
    mc_check_calc("7 kHz: 9142.86 ticks round UP to 9143 (ARR 9142)", TIMER_HZ, 7000u, true, 0u, 9142u);
    mc_check_calc("1 Hz: the smallest PSC that fits is 976, ARR 65506", TIMER_HZ, 1u, true, 976u, 65506u);
    mc_check_calc("32 MHz, the fastest: PSC 0, ARR 1", TIMER_HZ, 32000000u, true, 0u, 1u);
    mc_check_calc("0 Hz: refused (no division by zero)", TIMER_HZ, 0u, false, 0u, 0u);
    mc_check_calc("32 000 001 Hz: refused (a period needs 2 ticks)", TIMER_HZ, 32000001u, false, 0u, 0u);
    mc_check_calc("65.536 MHz clock, 1 kHz: 65 536 ticks > ARR max 0xFFFE: PSC 1, ARR 32767",
                  65536000u, 1000u, true, 1u, 32767u);
    mc_check_calc("4.29 GHz clock, 1 kHz: rounding without 32-bit overflow: PSC 65, ARR 65074",
                  0xFFFFFFFFu, 1000u, true, 65u, 65074u);
    mc_check_calc("4.29 GHz clock, 1 Hz: refused (PSC would need 17 bits)", 0xFFFFFFFFu, 1u, false, 0u, 0u);

    hw_section("pwm_duty_to_ccr: duty in percent to CCR");
    hw_check_dec("ARR 63999, 25 %: CCR 16000", 16000u, pwm_duty_to_ccr(63999u, 25u));
    hw_check_dec("ARR 63999, 0 %: CCR 0 (always low)", 0u, pwm_duty_to_ccr(63999u, 0u));
    hw_check_dec("ARR 63999, 100 %: CCR = ARR + 1 (CCR = ARR leaves a 1-tick low pulse)",
                 64000u, pwm_duty_to_ccr(63999u, 100u));
    hw_check_dec("ARR 9142, 37 %: 3382.91 rounds to 3383", 3383u, pwm_duty_to_ccr(9142u, 37u));
    hw_check_dec("ARR 63999, 150 %: counts as 100 %", 64000u, pwm_duty_to_ccr(63999u, 150u));
    hw_check_dec("ARR 0xFFFE, 100 %: 65535 still fits the 16-bit CCR4", 65535u, pwm_duty_to_ccr(0xFFFEu, 100u));

    hw_section("capture_extend: wraps * 65536 + CCR, and the pending wrap");
    hw_check_dec("no wraps: the CCR value itself", 1000u, capture_extend(0u, false, 1000u));
    hw_check_dec("100 Hz: 9 wraps + 50176 = 640 000 ticks", 640000u, capture_extend(9u, false, 50176u));
    hw_check_dec("wrap pending, CCR 100 (small): the edge came after it: 4 wraps",
                 4u * 65536u + 100u, capture_extend(3u, true, 100u));
    hw_check_dec("wrap pending, CCR 0xFFF0 (large): the edge came before it: 3 wraps",
                 3u * 65536u + 0xFFF0u, capture_extend(3u, true, 0xFFF0u));
    hw_check_dec("the most wraps the interrupt keeps (0x7FFF) + the pending one",
                 0x80000005u, capture_extend(CAPTURE_WRAPS_MAX, true, 5u));

    hw_section("capture_compute: frequency, duty and \"no signal\"");
    mc_check_compute("64000 ticks, 16000 high: 1000 Hz, 250 per mille",
                     mc_sample(64000u, 16000u, 10u, 1000u), 1000u, true, 1000u, 250u);
    mc_check_compute("640 000 ticks, 576 000 high: 100 Hz, 900 per mille",
                     mc_sample(640000u, 576000u, 10u, 1000u), 1050u, true, 100u, 900u);
    mc_check_compute("10 Hz, 90 %: high x 1000 = 5.76e9 needs 64 bits",
                     mc_sample(6400000u, 5760000u, 10u, 1000u), 1000u, true, 10u, 900u);
    mc_check_compute("64003 ticks: 999.95 Hz rounds to 1000, not down to 999",
                     mc_sample(64003u, 16000u, 10u, 1000u), 1000u, true, 1000u, 250u);
    mc_check_compute("3 ticks, 2 high: 666.7 rounds to 667, 21.33 MHz",
                     mc_sample(3u, 2u, 10u, 1000u), 1000u, true, 21333333u, 667u);
    mc_check_compute("exactly 200 ms (12 800 000 ticks): 5 Hz, still a signal",
                     mc_sample(12800000u, 6400000u, 10u, 1000u), 1000u, true, 5u, 500u);
    mc_check_compute("one tick longer than 200 ms: no signal",
                     mc_sample(12800001u, 6400000u, 10u, 1000u), 1000u, false, 0u, 0u);
    mc_check_compute("only 1 rising edge so far: no signal (that 'period' is the time since start-up)",
                     mc_sample(64000u, 16000u, 1u, 1000u), 1000u, false, 0u, 0u);
    mc_check_compute("period 0: no signal, and no division by zero",
                     mc_sample(0u, 0u, 10u, 1000u), 1000u, false, 0u, 0u);
    mc_check_compute("high time longer than the period: no signal",
                     mc_sample(64000u, 64001u, 10u, 1000u), 1000u, false, 0u, 0u);
    mc_check_compute("last edge exactly 200 ms ago: still a signal",
                     mc_sample(64000u, 16000u, 10u, 1000u), 1200u, true, 1000u, 250u);
    mc_check_compute("last edge 201 ms ago: no signal (and the old 1 kHz is gone)",
                     mc_sample(64000u, 16000u, 10u, 1000u), 1201u, false, 0u, 0u);
    mc_check_compute("tick wrapped, 0xFFFFFFF0 -> 0x10: 32 ms ago, still a signal",
                     mc_sample(64000u, 16000u, 10u, 0xFFFFFFF0u), 0x10u, true, 1000u, 250u);
    mc_check_compute("tick wrapped, 0xFFFFFF00 -> 0x10: 272 ms ago, no signal ('now > last + 200' says signal)",
                     mc_sample(64000u, 16000u, 10u, 0xFFFFFF00u), 0x10u, false, 0u, 0u);
}

#endif /* MATH_CHECKS_H */
