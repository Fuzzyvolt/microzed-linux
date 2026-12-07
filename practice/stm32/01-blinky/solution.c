/*
 * Project 01 - model solution. Compare with your exercise.c after you finish.
 */
#include "blinky.h"

/* ---------------- LEDs ---------------- */

static uint32_t led_pin(led_t led)
{
    return (led == LED_GREEN) ? LED_GREEN_PIN : LED_RED_PIN;
}

void led_init(void)
{
    uint32_t moder;

    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
    (void)RCC->AHB4ENR;

    GPIOC->BSRR = (1uL << LED_GREEN_PIN) | (1uL << LED_RED_PIN);    /* HIGH = off */

    moder = GPIOC->MODER;
    moder &= ~((3uL << (LED_GREEN_PIN * 2u)) | (3uL << (LED_RED_PIN * 2u)));
    moder |= (1uL << (LED_GREEN_PIN * 2u)) | (1uL << (LED_RED_PIN * 2u));
    GPIOC->MODER = moder;
}

void led_set(led_t led, bool on)
{
    uint32_t pin = led_pin(led);

    if (on) {
        GPIOC->BSRR = 1uL << (pin + 16u);
    } else {
        GPIOC->BSRR = 1uL << pin;
    }
}

void led_toggle(led_t led)
{
    uint32_t pin = led_pin(led);

    led_set(led, (GPIOC->ODR & (1uL << pin)) != 0u);
}

/* ---------------- SysTick: a 1 ms tick ---------------- */

volatile uint32_t g_tick_ms;

void SysTick_Handler(void)
{
    g_tick_ms = g_tick_ms + 1u;
}

void tick_init(void)
{
    SysTick->LOAD = (SYSCLK_HZ / 1000u) - 1u;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

uint32_t tick_ms(void)
{
    return g_tick_ms;
}

void tick_wait_ms(uint32_t ms)
{
    uint32_t start = tick_ms();

    while ((uint32_t)(tick_ms() - start) < ms) {
    }
}

/* ---------------- periodic timer (kata 06) ---------------- */

void every_init(every_t *timer, uint32_t period_ms)
{
    timer->start_ms = tick_ms();
    timer->period_ms = period_ms;
}

bool every_due(every_t *timer)
{
    if ((uint32_t)(tick_ms() - timer->start_ms) >= timer->period_ms) {
        timer->start_ms = timer->start_ms + timer->period_ms;
        return true;
    }
    return false;
}
