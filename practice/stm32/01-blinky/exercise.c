/*
 * Project 01 - blinky: LEDs, SysTick, a periodic timer. Your code goes here.
 * Read blinky.h (the registers) and README.md first.
 *
 * Every register name used below is defined in ST's stm32h735xx.h, for
 * example RCC_AHB4ENR_GPIOCEN or SysTick_CTRL_ENABLE_Msk. In VSCodium with
 * clangd, Ctrl+click a name to see its definition.
 *
 * Stuck? Hints for each function: practice/visual/gpio-tick.html, "Your turn".
 */
#include "blinky.h"

/* ---------------- LEDs ---------------- */

void led_init(void)
{
    /* TODO: both LED pins become outputs, with the LEDs off from the first
     *       moment (no flash). Every other pin of port C keeps its settings.
     *       A peripheral ignores you until its clock runs. */
}

void led_set(led_t led, bool on)
{
    /* TODO: one write to GPIOC->BSRR. The LEDs are active LOW. */
    (void)led;
    (void)on;
}

void led_toggle(led_t led)
{
    /* TODO: the opposite of what the pin does now. */
    (void)led;
}

/* ---------------- SysTick: a 1 ms tick ---------------- */

volatile uint32_t g_tick_ms;

void SysTick_Handler(void)
{
    /* TODO: called once per millisecond. */
}

void tick_init(void)
{
    /* TODO: SysTick_Handler runs every 1 ms, from the CPU clock (SYSCLK_HZ). */
}

uint32_t tick_ms(void)
{
    /* TODO: milliseconds since tick_init(). */
    return 0;
}

void tick_wait_ms(uint32_t ms)
{
    /* TODO: return after ms milliseconds, also across the wrap. */
    (void)ms;
}

/* ---------------- periodic timer (kata 06) ---------------- */

void every_init(every_t *timer, uint32_t period_ms)
{
    /* TODO: first time due: one period from now. */
    (void)timer;
    (void)period_ms;
}

bool every_due(every_t *timer)
{
    /* TODO: true once per period, no drift, wrap-safe (kata 06). */
    (void)timer;
    return false;
}
