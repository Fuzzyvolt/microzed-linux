# 05 - Periodic tasks: `vTaskDelay()` vs `xTaskDelayUntil()`

## Concept

"Sample the sensor every 100 ms" sounds simple, but there are two different ways to sleep.

**`vTaskDelay(100)` is a relative delay.** It means "sleep 100 ticks **from now**". "Now" comes after this cycle's work, so the real period is *work + 100 ms*. The error adds up every cycle, and the task drifts later and later.

**`xTaskDelayUntil(&last_wake, 100)` is an absolute delay.** It means "sleep until `last_wake + 100`, then set `last_wake += 100`". The wake times are fixed points on the time line (100, 200, 300 ...), whatever the work took.

```
time (ms)   100       200       300       400       500
ideal        |         |         |         |         |
UNTIL        [w]-------[www]-----[w]-------[wwww]----[ww]--     wakes on every mark
DELAY        [w]----------[www]-----------[w]-------------[wwww]------
                     +10          +40           +45             drift grows
             [w] = work, ---- = blocked
```

**Overrun.** If one cycle's work takes **longer** than the period (130 ms in this exercise), the next wake time has already passed. `xTaskDelayUntil()` then does not block at all and returns `pdFALSE`. It still adds one period to `last_wake`, so the task catches up: the next cycle starts at once, late, and the cycle after that is back on the grid. Check the return value. It is your "deadline missed" signal.

About the name: since FreeRTOS V10.4.2 the function is `xTaskDelayUntil()`, which returns `BaseType_t`. The old `vTaskDelayUntil()` is now a macro that calls it and throws the result away. Enable it with `INCLUDE_xTaskDelayUntil 1` in `FreeRTOSConfig.h` (already done).

## What to write

The `delay_task` is complete. Write `until_task`:

1. Keep a `TickType_t last_wake_time`, starting at `FIRST_WAKE_TICK`.
2. Same log line and same busy work as `delay_task`.
3. Sleep with `xTaskDelayUntil(&last_wake_time, period_ticks)`. If it returns `pdFALSE`, log an OVERRAN line.

## Build and run

```
make EX=05-delay-until && ./build/05-delay-until
```

Model answer:

```
make EX=05-delay-until SOLUTION=1 && ./build/05-delay-until-solution
```

## Expected output

The two tasks interleave in the log. These are the solution's lines sorted by task (exact ticks may vary by 1 or 2):

```
[   100] UNTIL: cycle  0 woke at   100 (ideal   100) drift    +0 ms, work  10 ms
[   200] UNTIL: cycle  1 woke at   200 (ideal   200) drift    +0 ms, work  30 ms
[   300] UNTIL: cycle  2 woke at   300 (ideal   300) drift    +0 ms, work   5 ms
[   400] UNTIL: cycle  3 woke at   400 (ideal   400) drift    +0 ms, work  45 ms
[   500] UNTIL: cycle  4 woke at   500 (ideal   500) drift    +0 ms, work  20 ms
[   600] UNTIL: cycle  5 woke at   600 (ideal   600) drift    +0 ms, work 130 ms
[   730] UNTIL: cycle  5 OVERRAN its 100 ms period: no sleep, next cycle starts at once
[   730] UNTIL: cycle  6 woke at   730 (ideal   700) drift   +30 ms, work  15 ms
[   800] UNTIL: cycle  7 woke at   800 (ideal   800) drift    +0 ms, work  25 ms

[   100] DELAY: cycle  0 woke at   100 (ideal   100) drift    +0 ms, work  10 ms
[   210] DELAY: cycle  1 woke at   210 (ideal   200) drift   +10 ms, work  30 ms
[   340] DELAY: cycle  2 woke at   340 (ideal   300) drift   +40 ms, work   5 ms
[   445] DELAY: cycle  3 woke at   445 (ideal   400) drift   +45 ms, work  45 ms
[   590] DELAY: cycle  4 woke at   590 (ideal   500) drift   +90 ms, work  20 ms
[   710] DELAY: cycle  5 woke at   710 (ideal   600) drift  +110 ms, work 130 ms
[   940] DELAY: cycle  6 woke at   940 (ideal   700) drift  +240 ms, work  15 ms
[  1055] DELAY: cycle  7 woke at  1055 (ideal   800) drift  +255 ms, work  25 ms
[  1180] DELAY: cycle  8 woke at  1180 (ideal   900) drift  +280 ms, work  10 ms
```

Patterns to look for:

- UNTIL drift stays at 0, or 1 to 2 ms of simulator jitter. The only exception is the single cycle after the overrun.
- DELAY drift only grows. After each round of 8 workloads it is 280 ms later (10 + 30 + 5 + 45 + 20 + 130 + 15 + 25). After one minute it is several seconds off.

## Check yourself

1. Work out the DELAY drift for cycles 0 to 3 by hand from the workload table. Does it match the log?
2. Why must `last_wake_time` be a variable that survives between loop iterations, and not a local inside the loop?
3. After the overrun, the UNTIL task runs cycle 6 right away. Is "catching up" what you want for a control loop? And for a data logger? What could you do instead? (Hint: reset `last_wake_time = xTaskGetTickCount()`.)
4. Both tasks have the same priority. What would change in the UNTIL log if a higher-priority task sometimes ran for 20 ms right at the wake time?
5. `xTaskDelayUntil()` keeps the **start** of each cycle on the grid. What does that mean for jitter in the moment a sample is taken, if the sample is taken at the end of a variable workload?

## Common mistakes

- **Using `vTaskDelay()` for a fixed rate.** Fine for "roughly every 100 ms" (blinking an LED). Wrong for sampling, control loops or anything with a rate in its spec.
- **Initialising `last_wake_time` once, long before the loop starts,** for example in `main()` before the scheduler runs. The first calls then find their wake time in the past and burst through several cycles at once. Initialise it right before the loop, with `xTaskGetTickCount()` or a known start tick.
- **Ignoring the `pdFALSE` return.** Overruns go unnoticed.
- **Periods that are not a whole number of ticks.** At 1000 Hz every ms value works. At 100 Hz, `pdMS_TO_TICKS(15)` becomes 1 tick (10 ms), because integer division rounds down.
- **A period task at too low a priority.** Its wake-up is on time, but it only *runs* when nothing higher is ready, so the jitter grows.

## Read more

- Kernel book, chapter 4 "Task Management" (the sections on the Blocked state and periodic tasks): <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch04.md>
- `xTaskDelayUntil()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/03-xTaskDelayUntil>
- `vTaskDelay()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/02-Task-control/01-vTaskDelay>
