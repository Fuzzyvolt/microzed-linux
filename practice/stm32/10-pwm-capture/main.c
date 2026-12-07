/*
 * Project 10 - self-checks, then a breathing LED. Given: do not change.
 *
 * Wiring: ONE jumper wire from D5 to D3 (Arduino header CN8). The checks
 * of the maths and the registers pass without it; the measurements don't.
 */
#include "cycles.h"
#include "hwcheck.h"
#include "pwm_capture.h"
#include "math_checks.h"

#define MS_CYCLES (SYSCLK_HZ / 1000u)

/* How much of the time a pin is HIGH, in per mille, by reading IDR as fast
 * as possible for ms milliseconds. IDR shows the pin level in AF mode too. */
static uint32_t pin_high_permille(const GPIO_TypeDef *port, uint32_t pin, uint32_t ms)
{
    uint32_t high = 0;
    uint32_t total = 0;
    uint32_t start = cycles_now();

    while ((uint32_t)(cycles_now() - start) < ms * MS_CYCLES) {
        if ((port->IDR & (1uL << pin)) != 0u) {
            high++;
        }
        total++;
    }
    return (uint32_t)(((uint64_t)high * 1000u + total / 2u) / total);
}

static bool d3_high(void)
{
    return (GPIOA->IDR & (1uL << CAPTURE_PIN)) != 0u;
}

/* Wait for n new rising edges, or max_ms. Returns the number seen. */
static uint32_t wait_edges(uint32_t n, uint32_t max_ms)
{
    uint32_t edges0 = capture_edges();
    uint32_t start = tick_ms();

    while ((uint32_t)(capture_edges() - edges0) < n && (uint32_t)(tick_ms() - start) < max_ms) {
    }
    return capture_edges() - edges0;
}

/* Set the PWM and measure it. The first period after a change can be part
 * old, part new: wait for 3 new rising edges, then read. */
static bool measure(uint32_t freq_hz, uint32_t duty_percent, capture_result_t *out)
{
    out->freq_hz = 0;
    out->duty_permille = 0;
    if (!pwm_set(freq_hz, duty_percent)) {
        return false;
    }
    (void)wait_edges(3u, 400u);
    return capture_read(out);
}

static void check_pwm(void)
{
    uint32_t mask;

    hw_section("PWM on TIM1 channel 4: pwm_init(1000 Hz, 25 %)");
    hw_check_true("pwm_init(1000, 25) returns true", pwm_init(1000u, 25u));
    hw_check_dec("TIM1->PSC = 0", 0u, TIM1->PSC);
    hw_check_dec("TIM1->ARR = 63999", 63999u, TIM1->ARR);
    hw_check_dec("TIM1->CCR4 = 16000 (25 % of 64000)", 16000u, TIM1->CCR4);
    mask = TIM_CCMR2_CC4S | TIM_CCMR2_OC4M;
    hw_check_u32("CCMR2: CC4S = 00 (output), OC4M = 0110 (PWM mode 1)",
                 TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1, TIM1->CCMR2 & mask);
    hw_check_true("CCMR2: OC4PE (CCR4 preload: a new duty waits for the next period)",
                  (TIM1->CCMR2 & TIM_CCMR2_OC4PE) != 0u);
    hw_check_u32("CR1: ARPE (ARR preload) and CEN (counting)",
                 TIM_CR1_ARPE | TIM_CR1_CEN, TIM1->CR1 & (TIM_CR1_ARPE | TIM_CR1_CEN));
    hw_check_u32("CCER: CC4E on, CC4P off (active high)",
                 TIM_CCER_CC4E, TIM1->CCER & (TIM_CCER_CC4E | TIM_CCER_CC4P));
    hw_check_true("BDTR: MOE (TIM1 is an advanced timer: no MOE, no output)",
                  (TIM1->BDTR & TIM_BDTR_MOE) != 0u);
    hw_check_range("PE14 (D5) is HIGH 25 % of the time (polled for 20 ms, per mille)",
                   230u, 270u, pin_high_permille(GPIOE, PWM_PIN, 20u));

    hw_section("pwm_set refuses what it can't do, and changes nothing");
    hw_check_true("pwm_set(0 Hz) returns false", !pwm_set(0u, 50u));
    hw_check_true("pwm_set(40 MHz) returns false", !pwm_set(40000000u, 50u));
    hw_check_dec("... and the PWM is still 1 kHz 25 % (ARR 63999, CCR4 16000)",
                 63999u + 16000u, TIM1->ARR + TIM1->CCR4);
}

static void check_capture_registers(void)
{
    uint32_t ccer_mask = TIM_CCER_CC1E | TIM_CCER_CC1P | TIM_CCER_CC1NP
                       | TIM_CCER_CC2E | TIM_CCER_CC2P | TIM_CCER_CC2NP;
    uint32_t dier_mask = TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_UIE;

    hw_section("Capture on TIM2: capture_init()");
    capture_init();
    hw_check_dec("TIM2->PSC = 0 (64 MHz)", 0u, TIM2->PSC);
    hw_check_u32("TIM2->ARR = 0xFFFF (wraps like a 16-bit timer)", 0xFFFFu, TIM2->ARR);
    hw_check_u32("CCMR1: CC1S = 01 (IC1 from TI1), CC2S = 10 (IC2 from TI1 too)",
                 TIM_CCMR1_CC1S_0 | TIM_CCMR1_CC2S_1, TIM2->CCMR1 & (TIM_CCMR1_CC1S | TIM_CCMR1_CC2S));
    hw_check_u32("CCER: CC1E, CC2E on; CC1P = 0 (rising), CC2P = 1 (falling)",
                 TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC2P, TIM2->CCER & ccer_mask);
    hw_check_u32("SMCR: TS = 00101 (TI1FP1), SMS = 0100 (reset mode)",
                 TIM_SMCR_TS_2 | TIM_SMCR_TS_0 | TIM_SMCR_SMS_2, TIM2->SMCR & (TIM_SMCR_TS | TIM_SMCR_SMS));
    hw_check_u32("CR1: URS (the reset by an edge doesn't set UIF) and CEN",
                 TIM_CR1_URS | TIM_CR1_CEN, TIM2->CR1 & (TIM_CR1_URS | TIM_CR1_CEN));
    hw_check_u32("DIER: CC1IE, CC2IE, UIE", dier_mask, TIM2->DIER & dier_mask);
    hw_check_dec("NVIC: the TIM2 interrupt is enabled", 1u, NVIC_GetEnableIRQ(TIM2_IRQn));
}

typedef struct {
    uint32_t freq_hz;
    uint32_t duty_percent;
    const char *freq_name;
    const char *duty_name;
} setting_t;

static const setting_t k_settings[] = {
    { 1000u, 25u, "1 kHz 25 %: frequency (Hz)", "1 kHz 25 %: duty (per mille)" },
    { 10000u, 50u, "10 kHz 50 %: frequency (Hz)", "10 kHz 50 %: duty (per mille)" },
    { 100u, 90u, "100 Hz 90 % (9 wraps per period): frequency (Hz)", "100 Hz 90 %: duty (per mille)" },
    { 20000u, 10u, "20 kHz 10 %: frequency (Hz)", "20 kHz 10 %: duty (per mille)" },
    { 500u, 50u, "500 Hz 50 % (1 wrap per period): frequency (Hz)", "500 Hz 50 %: duty (per mille)" },
    { 20u, 75u, "20 Hz 75 % (48 wraps per period): frequency (Hz)", "20 Hz 75 %: duty (per mille)" },
};

static void check_measurements(void)
{
    uint32_t i;
    uint32_t edges;

    hw_section("The wire: D5 -> D3");
    (void)pwm_set(1000u, 25u);
    edges = wait_edges(10u, 100u);
    hw_check_true("rising edges arrive on D3 (10 in 100 ms at 1 kHz)", edges >= 10u);
    if (edges == 0u) {
        uart_puts("  hint  no edges at all: is the jumper wire from D5 to D3 in? Is PE14 above 0 %?\n");
    }

    hw_section("Measured by TIM2 (frequency +-1 %, duty +-5 per mille)");
    for (i = 0; i < sizeof(k_settings) / sizeof(k_settings[0]); i++) {
        const setting_t *s = &k_settings[i];
        capture_result_t r;
        uint32_t tol = s->freq_hz / 100u;

        if (tol == 0u) {
            tol = 1u;
        }
        if (measure(s->freq_hz, s->duty_percent, &r)) {
            hw_check_range(s->freq_name, s->freq_hz - tol, s->freq_hz + tol, r.freq_hz);
            hw_check_range(s->duty_name, s->duty_percent * 10u - 5u, s->duty_percent * 10u + 5u, r.duty_permille);
        } else {
            hw_fail(s->freq_name);
            uart_puts("no signal\n");
            hw_fail(s->duty_name);
            uart_puts("no signal\n");
        }
    }
}

static void check_no_signal(void)
{
    capture_result_t r;

    hw_section("0 % and 100 %: no edges, so \"no signal\", not the last value");
    hw_check_true("1 kHz 25 % first: a signal", measure(1000u, 25u, &r));

    (void)pwm_set(1000u, 0u);
    tick_wait_ms(CAPTURE_TIMEOUT_MS + 50u);
    hw_check_dec("0 %: CCR4 = 0", 0u, TIM1->CCR4);
    hw_check_true("0 %: no signal (not the old 1 kHz 25 %)", !capture_read(&r));
    hw_check_dec("... and the result is 0 Hz", 0u, r.freq_hz);
    hw_check_true("0 %: D3 is LOW", !d3_high());

    (void)pwm_set(1000u, 100u);
    tick_wait_ms(CAPTURE_TIMEOUT_MS + 50u);
    hw_check_dec("100 %: CCR4 = ARR + 1 = 64000", 64000u, TIM1->CCR4);
    hw_check_true("100 %: no signal (CCR4 = ARR would give a 1-tick pulse per period)", !capture_read(&r));
    hw_check_true("100 %: D3 is HIGH", d3_high());

    hw_check_true("back to 1 kHz 25 %: a signal again", measure(1000u, 25u, &r));
}

static void print_result(void)
{
    capture_result_t r;

    if (capture_read(&r)) {
        uart_put_u32(r.freq_hz);
        uart_puts(" Hz, duty ");
        uart_put_u32(r.duty_permille / 10u);
        uart_puts(".");
        uart_put_u32(r.duty_permille % 10u);
        uart_puts(" %\n");
    } else {
        uart_puts("no signal\n");
    }
}

int main(void)
{
    uint32_t step = 0;
    uint32_t next_step_ms;
    uint32_t next_print_ms;

    uart_init();
    led_init();
    tick_init();
    cycles_init();
    pins_init();
    uart_puts("\n\n######## Project 10 - PWM and input capture\n");

    math_checks_run();
    check_pwm();
    check_capture_registers();
    check_measurements();
    check_no_signal();
    hw_summary();

    uart_puts("\nNow breathing: 1 kHz, duty 0 -> 100 -> 0 % every 4 s. The green LED shows\n"
              "what TIM2 sees on D3. Red stays on if a check failed.\n");
    led_set(LED_RED, g_hw_checks_failed != 0);
    next_step_ms = tick_ms();
    next_print_ms = tick_ms();
    for (;;) {
        if ((int32_t)(tick_ms() - next_step_ms) >= 0) {
            uint32_t tri;

            next_step_ms += 20u;
            step = (step + 1u) % 200u;
            tri = (step < 100u) ? step : 200u - step;          /* 0..100..0 */
            (void)pwm_set(1000u, tri * tri / 100u);            /* squared: looks more even to the eye */
        }
        if ((int32_t)(tick_ms() - next_print_ms) >= 0) {
            next_print_ms += 1000u;
            print_result();
        }
    }
}
