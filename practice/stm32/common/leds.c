/*
 * leds.c - the two user LEDs. Given (project 01's model solution).
 */
#include "board.h"

static uint32_t led_pin(led_t led)
{
    return (led == LED_GREEN) ? LED_GREEN_PIN : LED_RED_PIN;
}

void led_init(void)
{
    uint32_t moder;

    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;    /* clock for port C */
    (void)RCC->AHB4ENR;                     /* read back: the clock is on before we use the port */

    /* Off first (pins HIGH, the LEDs are active low), then make them outputs,
     * so they don't flash on for a moment. */
    GPIOC->BSRR = (1uL << LED_GREEN_PIN) | (1uL << LED_RED_PIN);

    /* MODER: 2 bits per pin, 01 = output. Clear, then set (kata 05). */
    moder = GPIOC->MODER;
    moder &= ~((3uL << (LED_GREEN_PIN * 2u)) | (3uL << (LED_RED_PIN * 2u)));
    moder |= (1uL << (LED_GREEN_PIN * 2u)) | (1uL << (LED_RED_PIN * 2u));
    GPIOC->MODER = moder;
}

void led_set(led_t led, bool on)
{
    uint32_t pin = led_pin(led);

    /* BSRR: bits 0..15 set a pin HIGH, bits 16..31 set it LOW, in one write. */
    if (on) {
        GPIOC->BSRR = 1uL << (pin + 16u);   /* LOW = on */
    } else {
        GPIOC->BSRR = 1uL << pin;           /* HIGH = off */
    }
}

void led_toggle(led_t led)
{
    uint32_t pin = led_pin(led);

    led_set(led, (GPIOC->ODR & (1uL << pin)) != 0u);   /* HIGH (off) -> on */
}
