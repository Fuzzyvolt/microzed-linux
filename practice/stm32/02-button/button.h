/*
 * button.h - project 02. Do not change this file; write exercise.c.
 *
 * The USER button (blue) is on PC13. It reads 1 while pressed, with the
 * pin's internal pull-down holding it at 0 otherwise:
 *
 *   GPIOC->MODER  field of pin 13 = 00 (input)
 *   GPIOC->PUPDR  field of pin 13 = 10 (pull-down)    2 bits per pin, like MODER
 *   GPIOC->IDR    bit 13 = the pin level now
 *
 * A mechanical button bounces for a few milliseconds when pressed or
 * released, so the raw input goes through three stages:
 *
 *   button_raw()  ->  debounce_update()  ->  press_update()  ->  mode_next()
 *   1 0 1 1 0 1 1     stable: 0 ... 1         SHORT or LONG       OFF -> SLOW -> ...
 *
 * All three take the time as a parameter (now_ms) instead of calling
 * tick_ms() themselves. That makes them easy to test with exact times:
 * main.c checks them before it uses the real button.
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

/* button_init() and button_raw() are declared in board.h. */

/* ---- debounce (kata 06) ----
 * The stable value changes only after the raw input has held the new value
 * for DEBOUNCE_MS without a change. Every change of raw restarts the wait. */
#define DEBOUNCE_MS 20u

typedef struct {
    bool stable;            /* debounced value */
    bool last_raw;          /* raw value on the previous call */
    uint32_t changed_ms;    /* when raw last changed */
} debounce_t;

void debounce_init(debounce_t *db, bool initial, uint32_t now_ms);
bool debounce_update(debounce_t *db, bool raw, uint32_t now_ms);

/* ---- short and long presses ----
 *
 *   pressed: ____|‾‾‾‾‾‾|_____________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|____
 *                       ^ SHORT                   ^ LONG (once)  ^ nothing
 *                  < 800 ms               <-- 800 ms -->
 *
 * SHORT when released before LONG_PRESS_MS. LONG as soon as it has been
 * held for LONG_PRESS_MS (while still held, once), and then no SHORT on
 * release. Use wrap-safe time differences. */
#define LONG_PRESS_MS 800u

typedef enum {
    PRESS_NONE,
    PRESS_SHORT,
    PRESS_LONG
} press_event_t;

typedef struct {
    bool down;              /* pressed on the previous call */
    uint32_t down_ms;       /* when it was pressed */
    bool long_sent;         /* PRESS_LONG already returned for this press */
} press_t;

void press_init(press_t *press);
press_event_t press_update(press_t *press, bool pressed, uint32_t now_ms);

/* ---- LED modes: a small state machine (kata 07) ----
 *
 *        SHORT        SHORT        SHORT
 *   OFF ------> SLOW ------> FAST ------> ALTERNATE
 *    ^                                        |
 *    +----------------- SHORT ----------------+
 *
 *   LONG from any mode: back to OFF.  PRESS_NONE: stay.
 */
typedef enum {
    MODE_OFF,
    MODE_SLOW,          /* green blinks, 1 Hz */
    MODE_FAST,          /* green blinks, 5 Hz */
    MODE_ALTERNATE      /* green and red take turns */
} led_mode_t;

led_mode_t mode_next(led_mode_t mode, press_event_t event);

#endif /* BUTTON_H */
