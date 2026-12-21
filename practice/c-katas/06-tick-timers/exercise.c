/*
 * Kata 06 - tick timers (every_500ms and debounce). Your code goes here.
 * Read timers.h (the wrap rule and the two timing pictures) and README.md.
 * The only clock you may use is HAL_GetTick().
 *
 * Stuck? Hints for each function: practice/visual/tick-timers.html, "Your turn".
 */
#include "fake_hal.h"
#include "timers.h"

void every_init(every_t *timer)
{
    /* TODO: the first deadline is one period from now. */
    (void)timer;
}

bool every_500ms(every_t *timer)
{
    /* TODO: true once per period, with no drift when a check comes late,
     *       and still right when the tick wraps past 0xFFFFFFFF. */
    (void)timer;
    return false;
}

void debounce_init(debounce_t *db, bool initial)
{
    /* TODO: start with "initial" as the stable value, as of now. */
    (void)db;
    (void)initial;
}

bool debounce_update(debounce_t *db, bool raw)
{
    /* TODO: return the stable value. It changes only after raw has held a new
     *       value for DEBOUNCE_MS; every bounce restarts the wait. */
    (void)db;
    (void)raw;
    return false;
}
