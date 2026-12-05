/*
 * fake_hal.h - a stand-in for the ST HAL millisecond tick, so timing code can
 * be tested on a PC. Given: do not change.
 *
 * On the real chip HAL_GetTick() returns uwTick, a uint32_t that the SysTick
 * interrupt increments every 1 ms. It wraps from 0xFFFFFFFF to 0 after about
 * 49.7 days, so timing code must keep working across that wrap.
 *
 * Here the test sets the time itself: nothing moves unless the test says so.
 */
#ifndef FAKE_HAL_H
#define FAKE_HAL_H

#include <stdint.h>

/* Same name and type as the ST HAL function. Your code calls this. */
uint32_t HAL_GetTick(void);

/* Test controls (only test.c calls these). */
void fake_tick_set(uint32_t ms);
void fake_tick_advance(uint32_t ms);

#endif /* FAKE_HAL_H */
