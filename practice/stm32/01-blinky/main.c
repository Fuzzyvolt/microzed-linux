/*
 * Project 01 - self-checks, then blink. Given: do not change.
 *
 * Output goes to the serial port (115200 baud). Press the black RESET
 * button on the board to run the checks again.
 */
#include "blinky.h"
#include "cycles.h"
#include "hwcheck.h"

#define GPIOC_MODER_RESET 0xFFFFFFFFu   /* every pin analog after reset (RM0468) */
#define MS_CYCLES (SYSCLK_HZ / 1000u)

static uint32_t pin_mode(uint32_t pin)
{
    return (GPIOC->MODER >> (pin * 2u)) & 3u;
}

static bool pin_high(uint32_t pin)
{
    return (GPIOC->ODR & (1uL << pin)) != 0u;
}

static void check_leds(void)
{
    hw_section("LEDs: GPIOC->MODER (2 bits per pin) and the pin levels");
    led_init();
    hw_check_u32("PC3 (green) mode is 01 = output", 1u, pin_mode(LED_GREEN_PIN));
    hw_check_u32("PC2 (red) mode is 01 = output", 1u, pin_mode(LED_RED_PIN));
    hw_check_u32("the other 14 pins of port C are untouched (still 11 = analog)",
                 GPIOC_MODER_RESET & ~0xF0u, GPIOC->MODER & ~0xF0u);
    hw_check_true("both LEDs off after led_init (pins HIGH)", pin_high(LED_GREEN_PIN) && pin_high(LED_RED_PIN));

    led_set(LED_GREEN, true);
    hw_check_true("led_set(GREEN, on): PC3 LOW", !pin_high(LED_GREEN_PIN));
    hw_check_true("... and PC2 not changed", pin_high(LED_RED_PIN));
    led_set(LED_GREEN, false);
    hw_check_true("led_set(GREEN, off): PC3 HIGH", pin_high(LED_GREEN_PIN));
    led_set(LED_RED, true);
    hw_check_true("led_set(RED, on): PC2 LOW", !pin_high(LED_RED_PIN));
    led_toggle(LED_RED);
    hw_check_true("led_toggle(RED): off again", pin_high(LED_RED_PIN));
    led_toggle(LED_RED);
    hw_check_true("led_toggle(RED): on again", !pin_high(LED_RED_PIN));
    led_set(LED_RED, false);
}

static void check_tick(void)
{
    uint32_t t0;
    uint32_t t1;
    uint32_t c0;

    hw_section("SysTick: a 1 ms tick (timed against the CPU cycle counter)");
    tick_init();
    hw_check_dec("SysTick->LOAD = 64 MHz / 1000 - 1", 63999u, SysTick->LOAD);
    hw_check_u32("SysTick->CTRL: CLKSOURCE | TICKINT | ENABLE",
                 SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk,
                 SysTick->CTRL & (SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk));

    t0 = tick_ms();
    cycles_wait(1000u * MS_CYCLES);
    t1 = tick_ms();
    hw_check_range("ticks counted in exactly 1 s of CPU cycles", 999u, 1001u, t1 - t0);

    c0 = cycles_now();
    tick_wait_ms(100);
    hw_check_range("tick_wait_ms(100) lasts 100 ms (measured in ms of cycles)",
                   99u, 101u, (cycles_now() - c0) / MS_CYCLES);
}

/* Stop the SysTick interrupt, so g_tick_ms only changes when we write it:
 * the same idea as kata 06's fake HAL_GetTick(). */
static void time_freeze(bool frozen)
{
    if (frozen) {
        SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
        SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;     /* drop a tick that was already pending */
    } else {
        SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
    }
}

static void expect_due(every_t *timer, uint32_t now, bool expected, const char *what)
{
    g_tick_ms = now;
    hw_check_true(what, every_due(timer) == expected);
}

static void check_every(void)
{
    every_t timer;
    uint32_t saved;

    hw_section("every_due with the tick frozen: wrap and drift");
    time_freeze(true);
    saved = g_tick_ms;

    g_tick_ms = 0xFFFFFF00u;                    /* 256 ms before the 32-bit wrap */
    every_init(&timer, 500u);
    expect_due(&timer, 0xFFFFFF05u, false, "5 ms after init: not due ('now >= start + 500' says due!)");
    expect_due(&timer, 0x000000F3u, false, "499 ms after init, past the wrap: not due");
    expect_due(&timer, 0x000000F4u, true, "500 ms after init: due");
    expect_due(&timer, 0x000000F5u, false, "501 ms: not due again (start moved forward?)");
    expect_due(&timer, 0x000002E8u, true, "1000 ms after init: due");

    g_tick_ms = 1000u;
    every_init(&timer, 100u);
    expect_due(&timer, 1150u, true, "checked 50 ms late: due");
    expect_due(&timer, 1199u, false, "next one is at 1200, not 1250: not due at 1199");
    expect_due(&timer, 1200u, true, "due at 1200 (no drift)");

    g_tick_ms = saved;
    time_freeze(false);
}

int main(void)
{
    every_t blink;

    uart_init();
    cycles_init();
    uart_puts("\n\n######## Project 01 - blinky\n");

    check_leds();
    check_tick();
    check_every();
    hw_summary();

    uart_puts("\nNow blinking the green LED at 1 Hz. Red stays on if a check failed.\n");
    led_set(LED_RED, g_hw_checks_failed != 0);
    every_init(&blink, 500u);
    for (;;) {
        if (every_due(&blink)) {
            led_toggle(LED_GREEN);
        }
    }
}
