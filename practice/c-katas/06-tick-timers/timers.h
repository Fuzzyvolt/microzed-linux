/*
 * timers.h - two non-blocking timing helpers built on HAL_GetTick().
 * Do not change this file; write exercise.c.
 *
 * The one rule that makes both work across the tick wrap:
 *
 *     elapsed = now - start;          (uint32_t subtraction)
 *     if (elapsed >= period) ...
 *
 * Unsigned subtraction is done modulo 2^32, so 0x00000010 - 0xFFFFFFF0 = 0x20
 * (32 ms), which is the right answer. The tempting version
 *
 *     if (now >= start + period) ...
 *
 * breaks: start + period wraps to a small number and the test is true at once.
 *
 *
 * 1) Periodic flag, fixed schedule (no drift):
 *
 *    start      +500       +1000      +1500      +2000
 *      |----------|----------|----------|----------|
 *                 ^ true     ^ true     ^ true (even if checked at +1600)
 *
 *    When a period has passed, move the start forward by exactly 500 ms
 *    (start += 500), not to "now", so a late check does not shift the
 *    following deadlines. Assume the caller checks at least once per period.
 *
 *
 * 2) Debounce: the stable (debounced) value only changes after the raw input
 *    has held the new value for DEBOUNCE_MS without interruption.
 *
 *    raw:     ___|‾|_|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|____________________
 *    stable:  _______________________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|_____
 *                        <-- 20 ms -->                    <-- 20 ms -->
 *
 *    Every time raw changes, restart the 20 ms wait. The function is called
 *    from the main loop at irregular times (not every ms).
 */
#ifndef TIMERS_H
#define TIMERS_H

#include <stdbool.h>
#include <stdint.h>

#define EVERY_PERIOD_MS 500u
#define DEBOUNCE_MS     20u

typedef struct {
    uint32_t start_ms;      /* start of the current period */
} every_t;

/* Start the schedule now (first deadline = now + 500 ms). */
void every_init(every_t *timer);

/* True once each time a 500 ms deadline has passed, false otherwise. */
bool every_500ms(every_t *timer);

typedef struct {
    bool stable;            /* debounced value, what the rest of the code uses */
    bool last_raw;          /* raw value seen on the previous call */
    uint32_t changed_ms;    /* HAL_GetTick() when raw last changed */
} debounce_t;

/* Start with stable = last_raw = initial, as of now. */
void debounce_init(debounce_t *db, bool initial);

/* Feed the current raw input; returns the (possibly updated) stable value. */
bool debounce_update(debounce_t *db, bool raw);

#endif /* TIMERS_H */
