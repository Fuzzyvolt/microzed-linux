/*
 * button.c - the USER button, raw. Given (project 02's model solution).
 */
#include "board.h"

void button_init(void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
    (void)RCC->AHB4ENR;

    /* MODER 00 = input. PUPDR 10 = pull-down (as ST's BSP sets it). */
    GPIOC->MODER &= ~(3uL << (BUTTON_PIN * 2u));
    GPIOC->PUPDR = (GPIOC->PUPDR & ~(3uL << (BUTTON_PIN * 2u))) | (2uL << (BUTTON_PIN * 2u));
}

bool button_raw(void)
{
    return (GPIOC->IDR & (1uL << BUTTON_PIN)) != 0u;
}
