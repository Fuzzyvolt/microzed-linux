/*
 * blinky.h - project 01. Do not change this file; write exercise.c.
 *
 * You write, in exercise.c:
 *   - the LED functions declared in board.h: led_init, led_set, led_toggle
 *   - the tick functions declared in board.h: tick_init, tick_ms,
 *     tick_wait_ms, plus SysTick_Handler and the counter g_tick_ms
 *   - a periodic timer, kata 06's every_500ms with any period:
 *     every_init and every_due below
 *
 * The LEDs, in registers (RM0468, "GPIO registers"):
 *
 *   RCC->AHB4ENR   bit GPIOCEN       clock for port C: nothing works without it
 *   GPIOC->MODER   2 bits per pin    00 input, 01 output, 10 alt. function, 11 analog
 *   GPIOC->BSRR    write-only        bit n: pin n HIGH; bit n+16: pin n LOW
 *   GPIOC->ODR     read              what the pins are driven to now
 *
 *   PC3 = green, PC2 = red. Active LOW: the LED is ON when the pin is LOW.
 *
 * SysTick (Cortex-M7 core timer, PM0253 "SysTick timer"):
 *
 *   LOAD = 64000 - 1    counts 63999 .. 0 at 64 MHz = 1 ms per round
 *   CTRL = CLKSOURCE (CPU clock) | TICKINT (raise the exception) | ENABLE
 *   on every 0 it calls SysTick_Handler(): add 1 to g_tick_ms
 */
#ifndef BLINKY_H
#define BLINKY_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

/* Milliseconds since tick_init(). Written by SysTick_Handler, read by
 * everyone else: volatile. Not static, so the self-check can move it
 * to just before the 32-bit wrap. */
extern volatile uint32_t g_tick_ms;

void SysTick_Handler(void);

/* A periodic timer that never drifts (kata 06):
 *
 *   start      +period    +2 period   +3 period
 *     |-----------|-----------|-----------|
 *                 ^ due       ^ due       ^ due (even if checked late)
 *
 * every_due() returns true once per period. Use the wrap-safe test
 * (uint32_t)(now - start) >= period, and move start forward by exactly
 * one period (not to "now"). */
typedef struct {
    uint32_t start_ms;
    uint32_t period_ms;
} every_t;

void every_init(every_t *timer, uint32_t period_ms);   /* first time due: now + period */
bool every_due(every_t *timer);

#endif /* BLINKY_H */
