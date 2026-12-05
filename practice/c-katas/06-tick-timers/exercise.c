/*
 * Kata 06 - tick timers (every_500ms and debounce). Your code goes here.
 * Read timers.h (the wrap rule and the two timing pictures) and README.md.
 * The only clock you may use is HAL_GetTick().
 */
#include "fake_hal.h"
#include "timers.h"

void every_init(every_t *timer)
{
    /* TODO: remember the current tick as the start of the first period */
    (void)timer;
}

bool every_500ms(every_t *timer)
{
    /* TODO:
     *   now     = HAL_GetTick()
     *   elapsed = now - timer->start_ms        (uint32_t: wrap-safe)
     *   if elapsed >= EVERY_PERIOD_MS:
     *       move start_ms forward by EVERY_PERIOD_MS (store it!)
     *       return true
     *   return false
     */
    (void)timer;
    return false;
}

void debounce_init(debounce_t *db, bool initial)
{
    /* TODO: stable and last_raw = initial, changed_ms = now */
    (void)db;
    (void)initial;
}

bool debounce_update(debounce_t *db, bool raw)
{
    /* TODO:
     *   now = HAL_GetTick()
     *   if raw differs from last_raw:
     *       it just changed (or bounced): remember raw and restart the wait (changed_ms = now)
     *   else if raw differs from stable and it has held for >= DEBOUNCE_MS:
     *       accept it: stable = raw
     *   return stable
     */
    (void)db;
    (void)raw;
    return false;
}
