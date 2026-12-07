/*
 * Project 01 - blinky: LEDs, SysTick, a periodic timer. Your code goes here.
 * Read blinky.h (the registers) and README.md first.
 *
 * Every register name used below is defined in ST's stm32h735xx.h, for
 * example RCC_AHB4ENR_GPIOCEN or SysTick_CTRL_ENABLE_Msk. In VSCodium with
 * clangd, Ctrl+click a name to see its definition.
 */
#include "blinky.h"

/* ---------------- LEDs ---------------- */

void led_init(void)
{
    /* TODO:
     *   1. RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN, then read it back once
     *      ((void)RCC->AHB4ENR) so the clock is running before step 2
     *   2. both LEDs OFF first: pins 2 and 3 HIGH, with one write to GPIOC->BSRR
     *   3. GPIOC->MODER: for pins 2 and 3, clear the 2-bit field, then set it
     *      to 01 (output). Read MODER once, change the copy, write it once.
     *      Leave every other pin's bits alone.
     */
}

void led_set(led_t led, bool on)
{
    /* TODO: pin = LED_GREEN_PIN or LED_RED_PIN.
     *       on  -> pin LOW:  GPIOC->BSRR = 1 << (pin + 16)
     *       off -> pin HIGH: GPIOC->BSRR = 1 << pin           */
    (void)led;
    (void)on;
}

void led_toggle(led_t led)
{
    /* TODO: read GPIOC->ODR: if the pin is HIGH (LED off), turn it on, else off. */
    (void)led;
}

/* ---------------- SysTick: a 1 ms tick ---------------- */

volatile uint32_t g_tick_ms;

void SysTick_Handler(void)
{
    /* TODO: add 1 to g_tick_ms */
}

void tick_init(void)
{
    /* TODO:
     *   SysTick->LOAD = SYSCLK_HZ / 1000 - 1
     *   SysTick->VAL  = 0                  (start counting from LOAD)
     *   SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk
     *                 | SysTick_CTRL_ENABLE_Msk
     */
}

uint32_t tick_ms(void)
{
    /* TODO: return g_tick_ms */
    return 0;
}

void tick_wait_ms(uint32_t ms)
{
    /* TODO: start = tick_ms(); wait while (uint32_t)(tick_ms() - start) < ms */
    (void)ms;
}

/* ---------------- periodic timer (kata 06) ---------------- */

void every_init(every_t *timer, uint32_t period_ms)
{
    /* TODO: start_ms = tick_ms(), period_ms = period_ms */
    (void)timer;
    (void)period_ms;
}

bool every_due(every_t *timer)
{
    /* TODO:
     *   if (uint32_t)(tick_ms() - start_ms) >= period_ms:
     *       start_ms += period_ms        (store it!)
     *       return true
     *   return false
     */
    (void)timer;
    return false;
}
