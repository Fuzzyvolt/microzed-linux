/*
 * Project 02 - button, debounce, presses, LED modes. Your code goes here.
 * Read button.h and README.md first.
 */
#include "button.h"

/* ---------------- the pin ---------------- */

void button_init(void)
{
    /* TODO:
     *   1. clock for port C (RCC->AHB4ENR), read it back once
     *   2. pin 13 MODER field = 00 (input)
     *   3. pin 13 PUPDR field = 10 (pull-down): clear the 2 bits, then set
     *   Leave the other pins alone: the LEDs are on port C too.
     */
}

bool button_raw(void)
{
    /* TODO: true if bit 13 of GPIOC->IDR is 1 */
    return false;
}

/* ---------------- debounce ---------------- */

void debounce_init(debounce_t *db, bool initial, uint32_t now_ms)
{
    /* TODO: stable = last_raw = initial, changed_ms = now_ms */
    (void)db;
    (void)initial;
    (void)now_ms;
}

bool debounce_update(debounce_t *db, bool raw, uint32_t now_ms)
{
    /* TODO (kata 06):
     *   if raw != last_raw: remember it and restart the wait (changed_ms = now_ms)
     *   else if raw != stable and (uint32_t)(now_ms - changed_ms) >= DEBOUNCE_MS:
     *       stable = raw
     *   return stable
     */
    (void)db;
    (void)raw;
    (void)now_ms;
    return false;
}

/* ---------------- short and long presses ---------------- */

void press_init(press_t *press)
{
    /* TODO: not down, down_ms = 0, long_sent = false */
    (void)press;
}

press_event_t press_update(press_t *press, bool pressed, uint32_t now_ms)
{
    /* TODO:
     *   just pressed (pressed && !down):  down = true, down_ms = now_ms,
     *                                     long_sent = false; NONE
     *   still held (pressed && down):     if !long_sent and held >= LONG_PRESS_MS:
     *                                         long_sent = true; LONG
     *   just released (!pressed && down): down = false;
     *                                     SHORT if !long_sent, else NONE
     *   otherwise: NONE
     */
    (void)press;
    (void)pressed;
    (void)now_ms;
    return PRESS_NONE;
}

/* ---------------- LED modes ---------------- */

led_mode_t mode_next(led_mode_t mode, press_event_t event)
{
    /* TODO: a switch on event, then on mode (see the picture in button.h).
     *       Write every case out; no arithmetic on the enum. */
    (void)event;
    return mode;
}
