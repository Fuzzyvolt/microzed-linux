/*
 * pwm_capture.h - project 10: make a PWM signal with one timer and measure
 * it with another. Do not change this file; write exercise.c.
 *
 * The only wiring: ONE jumper wire from D5 to D3 on the Arduino header
 * (both on CN8, the 8-pin header marked D0..D7).
 *
 *   TIM1 channel 4 --> PE14 = D5 ===== wire ===== D3 = PA0 --> TIM2 channels 1 and 2
 *   PWM out (AF1)                                             capture in (AF1)
 *
 * The user LEDs (PC2, PC3) have no timer function on this chip (DS13313,
 * alternate function table), so no timer can drive them. Instead, the given
 * capture interrupt copies what it sees on D3 to the green LED: the LED
 * breathes only if both your PWM and your capture work.
 *
 * Both timers count at 64 MHz. system.c sets every bus prescaler to 1, and
 * with RCC TIMPRE = 0 (reset value) a timer on an APB bus divided by 1 or 2
 * gets the AHB clock, rcc_hclk1 (RM0468, RCC; ST's HAL says the same in
 * stm32h7xx_hal_rcc_ex.h). One tick = 15.625 ns.
 *
 * ------------------------------------------------------------------------
 * Part 1: PWM mode 1 on TIM1 channel 4
 *
 *   counter clock = 64 MHz / (PSC + 1);  CNT counts 0, 1, ... ARR, 0, 1, ...
 *
 *   CNT    ARR -  /|    /|    /|
 *         CCR4 - /-|- -/-|- -/-|-
 *               /  |  /  |  /  |
 *   OC4   ‾‾‾‾|____|‾‾|____|‾‾|____     high while CNT < CCR4
 *         |<-(ARR+1)->|
 *
 *   f    = 64 MHz / ((PSC + 1) * (ARR + 1))
 *   duty = CCR4 / (ARR + 1).  CCR4 = 0: always low.  CCR4 = ARR + 1: always high.
 *
 * Registers (RM0468, "Advanced-control timers (TIM1/TIM8)"):
 *   TIM1->PSC, ARR, CCR4   16 bits each. All three are buffered ("preload"):
 *                          a write takes effect at the next update event (the
 *                          wrap from ARR to 0), so a period is never cut short.
 *   TIM1->CCMR2  CC4S = 00 (channel 4 is an output), OC4M = 0110 (PWM mode 1:
 *                TIM_CCMR2_OC4M_2 | TIM_CCMR2_OC4M_1), OC4PE = 1 (CCR4 preload)
 *   TIM1->CR1    ARPE = 1 (ARR preload), CEN = 1 (count)
 *   TIM1->CCER   CC4E = 1 (drive the pin), CC4P = 0 (active high)
 *   TIM1->BDTR   MOE = 1: "main output enable". TIM1 and TIM8 only (the
 *                advanced timers, made for motors): without MOE the pin stays
 *                idle even when everything else is right.
 *   TIM1->EGR    UG = 1 once at the start: copy PSC, ARR, CCR4 to the
 *                working registers now instead of at the first wrap.
 *
 * ------------------------------------------------------------------------
 * Part 2: PWM input mode on TIM2 (one pin, two capture channels)
 *
 *   D3 (PA0)   ___|‾‾‾‾‾‾‾‾‾|______________|‾‾‾‾‾‾‾‾‾|____
 *                 ^ rise      ^ fall         ^ rise
 *   CNT           0 -> counts up ...........  copied to CCR1 (period), then CNT = 0
 *                             CNT copied to CCR2 (high time)
 *
 *   TIM2->CCMR1  CC1S = 01: IC1 from TI1 (PA0).  CC2S = 10: IC2 ALSO from TI1.
 *   TIM2->CCER   CC1P = 0: IC1 on the rising edge.  CC2P = 1: IC2 on the falling edge.
 *                CC1E, CC2E = 1: capture on.  (CCxS can be written only while CCxE = 0.)
 *   TIM2->SMCR   TS = 00101: the trigger is TI1FP1 (the filtered rising edge of TI1)
 *                SMS = 0100: reset mode, the trigger resets CNT to 0
 *   TIM2->PSC    0: count at 64 MHz, 15.6 ns resolution
 *   TIM2->ARR    0xFFFF. TIM2 is a 32-bit timer; 0xFFFF makes it wrap every
 *                1.024 ms like the 16-bit timers (TIM3, TIM4, TIM12, ...), so
 *                you learn to handle the wrap.
 *   TIM2->CR1    URS = 1: only a real wrap sets UIF, not the reset by the
 *                trigger. CEN = 1.
 *   TIM2->DIER   CC1IE, CC2IE, UIE: interrupt on both edges and on each wrap
 *   NVIC_EnableIRQ(TIM2_IRQn)
 *
 * ------------------------------------------------------------------------
 * Part 3: slow signals, where the counter wraps inside one period
 *
 *   100 Hz = 640 000 ticks, but CNT only reaches 65 535:
 *
 *   CNT  0 ... 65535 | 0 ... 65535 | ... (9 wraps) ... | 0 ... 50176 ^ rise
 *   ticks = wraps * 65536 + CCR1 = 9 * 65536 + 50176 = 640 000
 *
 * The interrupt (timers.c, given) counts the wraps since the last rising
 * edge. The catch, as in project 04: a wrap and an edge can both be pending
 * when the interrupt runs. Which came first? The CCR value tells you. The
 * interrupt runs within microseconds, and half a wrap is 512 us, so:
 *
 *   wrap pending, CCR small (< 0x8000): the edge came AFTER the wrap: count it
 *   wrap pending, CCR large (>= 0x8000): the edge came BEFORE the wrap: don't
 *
 * ------------------------------------------------------------------------
 * Part 4: no edges, no answer
 *
 * At 0 % or 100 % duty the wire never changes: no edges, no interrupts, and
 * the last measurement just stays in memory. A reader that returns it would
 * say "1 kHz, 25 %" forever. capture_compute() says "no signal" when the
 * last rising edge is older than CAPTURE_TIMEOUT_MS, with kata 06's
 * wrap-safe test: (uint32_t)(now_ms - last_edge_ms) > CAPTURE_TIMEOUT_MS.
 */
#ifndef PWM_CAPTURE_H
#define PWM_CAPTURE_H

#include <stdbool.h>
#include <stdint.h>

#define TIMER_HZ            64000000u   /* TIM1 and TIM2 count at 64 MHz (PSC = 0) */
#define PWM_ARR_MAX         0xFFFEu     /* so that 100 % (CCR4 = ARR + 1) still fits in 16 bits */
#define PWM_PSC_MAX         0xFFFFu     /* PSC is 16 bits: divide by 1 .. 65536 */
#define CAPTURE_WRAP_TICKS  65536u      /* TIM2 ARR = 0xFFFF */
#define CAPTURE_HALF_WRAP   0x8000u
#define CAPTURE_TIMEOUT_MS  200u        /* no rising edge for longer: "no signal". Slowest: 5 Hz */
#define CAPTURE_WRAPS_MAX   0x7FFFu     /* the interrupt stops counting wraps here */

/* ======== Part 1 and 3: the maths. No registers: this also builds on
 * the laptop ("make host"). ======== */

typedef struct {
    uint32_t psc;
    uint32_t arr;
} pwm_timing_t;

/* PSC and ARR for freq_hz from a timer clock of timer_hz:
 *   - false (and *out unchanged) if freq_hz is 0, or above timer_hz / 2
 *     (a period needs at least 2 ticks), or so low that PSC > PWM_PSC_MAX
 *   - the SMALLEST prescaler that fits (finest duty steps):
 *       presc = timer_hz / (freq_hz * (PWM_ARR_MAX + 1)), rounded UP
 *   - then ticks = timer_hz / (freq_hz * presc), rounded to NEAREST
 *   - psc = presc - 1, arr = ticks - 1
 * Do the multiplications and the rounding in 64 bits. */
bool pwm_calc(uint32_t timer_hz, uint32_t freq_hz, pwm_timing_t *out);

/* CCR for a duty in percent: (arr + 1) * duty / 100, rounded to nearest.
 * Above 100 counts as 100. 0 % gives 0, 100 % gives arr + 1 (not arr!). */
uint32_t pwm_duty_to_ccr(uint32_t arr, uint32_t duty_percent);

/* One capture, made into a tick count since the last rising edge:
 *   wraps * 65536 + ccr, plus one more wrap if wrap_pending is true and the
 *   capture came after that wrap (ccr < CAPTURE_HALF_WRAP). See part 3. */
uint32_t capture_extend(uint32_t wraps, bool wrap_pending, uint32_t ccr);

/* What the interrupt saw last (a snapshot, taken with interrupts off). */
typedef struct {
    uint32_t period_ticks;      /* rising edge to rising edge */
    uint32_t high_ticks;        /* rising edge to falling edge, same period */
    uint32_t edges;             /* rising edges since capture_init() */
    uint32_t last_edge_ms;      /* tick_ms() at the last rising edge */
} capture_sample_t;

typedef struct {
    uint32_t freq_hz;           /* rounded to nearest */
    uint32_t duty_permille;     /* 250 = 25.0 %, rounded to nearest */
} capture_result_t;

/* Frequency and duty from a sample. Returns false ("no signal") and sets
 * *out to all zeros if:
 *   - fewer than 2 rising edges (the first one only starts a period)
 *   - the last rising edge is more than CAPTURE_TIMEOUT_MS before now_ms
 *     (wrap-safe!)
 *   - period_ticks is 0, or longer than CAPTURE_TIMEOUT_MS worth of ticks
 *   - high_ticks > period_ticks (a broken sample)
 * Otherwise fills *out and returns true. high_ticks * 1000 needs 64 bits. */
bool capture_compute(const capture_sample_t *sample, uint32_t now_ms, uint32_t timer_hz,
                     capture_result_t *out);

#ifndef HOST_TEST
/* ======== Part 2: the registers. Board only. ======== */

#include "board.h"

/* PWM on TIM1 channel 4, pin PE14 = D5. pwm_init() sets up the channel
 * (PWM mode 1, preloads, output on, MOE) and starts the timer. pwm_set()
 * changes frequency and duty; the change starts with the next period.
 * Both return false, and change nothing, if pwm_calc() refuses the frequency. */
bool pwm_init(uint32_t freq_hz, uint32_t duty_percent);
bool pwm_set(uint32_t freq_hz, uint32_t duty_percent);

/* PWM input mode on TIM2, pin PA0 = D3, with interrupts (see part 2). */
void capture_init(void);

/* ---- timers.c, given ---- */
#define PWM_PIN       14u           /* PE14 = Arduino D5, TIM1_CH4 is AF1 */
#define CAPTURE_PIN   0u            /* PA0  = Arduino D3, TIM2_CH1 is AF1 */

void pins_init(void);               /* clocks for GPIOA, GPIOE, TIM1, TIM2; PE14 and PA0 to AF1 */
void TIM2_IRQHandler(void);         /* counts wraps, takes the captures, mirrors D3 on the green LED */
void capture_snapshot(capture_sample_t *out);   /* copy with interrupts off */
bool capture_read(capture_result_t *out);       /* snapshot + capture_compute(..., tick_ms(), ...) */
uint32_t capture_edges(void);       /* rising edges seen so far */
#endif

#endif /* PWM_CAPTURE_H */
