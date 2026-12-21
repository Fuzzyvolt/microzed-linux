/*
 * Worked example for STM32 project 01: a buzzer that beeps for
 * 30 ms and switches itself off.
 * practice/visual/gpio-tick.html runs this program line by
 * line and explains it.
 * It runs on the laptop, not on the board: make example
 *
 * The registers have ST's real names, but example.h only pretends
 * to be the chip. The story: a buzzer on pin 1 of port E, on when
 * the pin is HIGH. It is not part of your board.
 */
#include <stdio.h>
#include "example.h"

#define PIN 1u

volatile uint32_t left;

void buzzer_init(void)
{
    RCC->AHB4ENR |=
        RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;

    uint32_t m = GPIOE->MODER;
    m &= ~(3u << (PIN * 2u));
    m |= 1u << (PIN * 2u);
    GPIOE->MODER = m;
}

void beep(uint32_t ticks)
{
    GPIOE->BSRR = 1u << PIN;
    left = ticks;
}

void SysTick_Handler(void)
{
    if (left > 0u) {
        left = left - 1u;
        if (left == 0u) {
            GPIOE->BSRR =
                1u << (PIN + 16u);
        }
    }
}

int main(void)
{
    buzzer_init();

    SysTick->LOAD = 640000u - 1u;
    SysTick->VAL = 0;
    SysTick->CTRL =
        SysTick_CTRL_CLKSOURCE_Msk
        | SysTick_CTRL_TICKINT_Msk
        | SysTick_CTRL_ENABLE_Msk;

    beep(3);
    while (left > 0u) {
        __WFI();
    }
    printf("beep done\n");
    return 0;
}
