/*
 * Kata 06 - tick timers. Model solution.
 */
#include "fake_hal.h"
#include "timers.h"

void every_init(every_t *timer)
{
    timer->start_ms = HAL_GetTick();
}

bool every_500ms(every_t *timer)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - timer->start_ms;   /* correct across the wrap */

    if (elapsed >= EVERY_PERIOD_MS) {
        /* Fixed schedule: the next deadline is 500 ms after the previous
         * deadline, not 500 ms after "now", so a late check causes no drift. */
        timer->start_ms = timer->start_ms + EVERY_PERIOD_MS;
        return true;
    }
    return false;
}

void debounce_init(debounce_t *db, bool initial)
{
    db->stable = initial;
    db->last_raw = initial;
    db->changed_ms = HAL_GetTick();
}

bool debounce_update(debounce_t *db, bool raw)
{
    uint32_t now = HAL_GetTick();

    if (raw != db->last_raw) {
        /* Raw input changed (a real edge or a bounce): restart the wait. */
        db->last_raw = raw;
        db->changed_ms = now;
    } else if (raw != db->stable) {
        uint32_t held_ms = now - db->changed_ms;    /* wrap-safe */

        if (held_ms >= DEBOUNCE_MS) {
            db->stable = raw;
        }
    } else {
        /* raw == last_raw == stable: nothing is happening */
    }

    return db->stable;
}
