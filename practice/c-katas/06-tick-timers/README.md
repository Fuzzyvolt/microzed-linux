# Kata 06: tick timers (every_500ms, debounce) with a fake HAL_GetTick

**Start here:** [`visual/tick-timers.html`](../../visual/tick-timers.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

On an STM32, `HAL_GetTick()` returns a 32-bit millisecond counter that SysTick increments. Non-blocking code never waits. Instead it asks: "has enough time passed since X?" Here the test controls the clock through `fake_hal.c`, so the timing is exact and repeatable. This includes the wrap from 0xFFFFFFFF to 0, which takes 49.7 days to reach on a real board.

```
wrap-safe:   (uint32_t)(now - start) >= period
             0x00000010 - 0xFFFFFFF0 = 0x00000020  (32 ms: correct)

wrong:       now >= start + period
             start + 500 = 0xFFFFFFF0 + 500 = 0x000001E4  (wrapped)
             now = 0xFFFFFFF5 >= 0x1E4  ->  true after 5 ms!
```

## What to write
`every_init`, `every_500ms`, `debounce_init` and `debounce_update` in `exercise.c`. The timing pictures are in `timers.h`.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run
```bash
make
```

## Traps this kata tests
- `now >= start + period`: fires at once near the wrap.
- `start = now` instead of `start += period`: the schedule drifts when a check is late.
- Computing the new start but not storing it: fires on every call.
- Not restarting the debounce wait on each bounce.
- `>` instead of `>=`: one tick late.

## Check yourself
1. Do `every_500ms` and the debounce still work if `HAL_GetTick()` is called only every 7 ms? What is the worst-case lateness?
2. If the main loop stalls for 1.3 s, how many times in a row does `every_500ms` return true? Is that what you want for a sensor read? For a heartbeat LED?
3. When is the subtraction trick *not* enough? (Hint: an interval longer than 2^32 ms.)
4. Where would `volatile` be needed on the real chip, and where not?
