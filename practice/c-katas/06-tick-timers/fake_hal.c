/*
 * fake_hal.c - the fake millisecond tick. Given: do not change.
 */
#include "fake_hal.h"

/* volatile, like the real uwTick that SysTick_Handler increments. */
static volatile uint32_t fake_tick_ms = 0;

uint32_t HAL_GetTick(void)
{
    return fake_tick_ms;
}

void fake_tick_set(uint32_t ms)
{
    fake_tick_ms = ms;
}

void fake_tick_advance(uint32_t ms)
{
    fake_tick_ms = fake_tick_ms + ms;   /* unsigned: wraps past 0xFFFFFFFF like the real one */
}
