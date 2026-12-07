/*
 * tick.c - a 1 ms tick from SysTick, like the ST HAL's HAL_GetTick().
 * Given (project 01's model solution).
 */
#include "board.h"

static volatile uint32_t g_tick_ms;

void SysTick_Handler(void)
{
    g_tick_ms = g_tick_ms + 1u;
}

void tick_init(void)
{
    /* SysTick counts down from LOAD to 0 at the CPU clock, then reloads and
     * raises its exception: 64 MHz / 64000 = once per millisecond. */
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
