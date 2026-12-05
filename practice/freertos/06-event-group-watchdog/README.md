# 06 - Software watchdog with an event group

## Concept

A hardware watchdog (IWDG on an STM32, for example) resets the MCU unless the firmware "kicks" it in time. If **any** task kicks it, a system where one task is stuck but the others run will never be reset. The usual pattern:

1. Each important task reports "I'm alive" once per cycle.
2. One watchdog task kicks the hardware watchdog **only if all of them reported** in the last window.

An **event group** is a set of bits (flags) that tasks can set, clear and wait on. A task can wait for **any** of several bits (OR) or **all** of them (AND), with a timeout. That makes it a good fit for the watchdog.

```
  SENSOR (100 ms) --xEventGroupSetBits(bit 0)--+
  COMMS  (150 ms) --xEventGroupSetBits(bit 1)--+-->  event group  [ . . . . . 2 1 0 ]
  LOGGER (200 ms) --xEventGroupSetBits(bit 2)--+                        |
                                                                        |
          WATCHDOG (prio 3): xEventGroupWaitBits(bits 0|1|2,            |
                                 clear on exit = pdTRUE,  <-------------+
                                 wait for all  = pdTRUE,
                                 timeout       = 500 ms)
              |
              +-- all 3 bits set   -> healthy: kick the hardware watchdog, clear, wait again
              +-- timeout (500 ms) -> look at which bits are missing -> report / reset
```

The parameters, one by one:

- **`uxBitsToWaitFor`** = `0x07`: the three worker bits.
- **`xClearOnExit = pdTRUE`**: if the wait **succeeds**, the kernel clears those bits as it returns, so every window starts from zero. Important detail: on a **timeout**, the bits are **not** cleared. The watchdog must clear them itself, or the bits left over from the failed window would count in the next one.
- **`xWaitForAllBits = pdTRUE`**: AND. With `pdFALSE` it would return as soon as **one** worker reported (OR), which is useless for a watchdog.
- **`xTicksToWait`** = `pdMS_TO_TICKS(500)`: the window. It must be longer than the slowest worker's period (200 ms), with margin.
- **Return value:** the bits as they were when the call ended (before clearing). On a timeout, the missing workers are the zero bits.

One event group bit-mask limit: with 32-bit ticks, bits 0 to 23 are yours and the top 8 bits belong to the kernel.

## What to write

The workers are complete. In `exercise.c`, write:

1. The `xEventGroupWaitBits()` call in `watchdog_task`, with the measured wait time.
2. The healthy branch (log) and the timeout branch (log, report, `xEventGroupClearBits()`).
3. `report_missing_workers()`: an indexed loop over `g_worker_configs` that logs every worker whose bit is 0.

## Build and run

```
make EX=06-event-group-watchdog && ./build/06-event-group-watchdog
```

Model answer:

```
make EX=06-event-group-watchdog SOLUTION=1 && ./build/06-event-group-watchdog-solution
```

## Expected output

```
[     0] main: window 500 ms, worker 1 hangs after 3000 ms. Stop with Ctrl-C.
[     0] WDOG: all 3 workers alive after 0 ms (healthy windows: 1)
[   200] WDOG: all 3 workers alive after 200 ms (healthy windows: 2)
[   400] WDOG: all 3 workers alive after 200 ms (healthy windows: 3)
...
[  2800] WDOG: all 3 workers alive after 200 ms (healthy windows: 15)
[  3000] COMMS: simulating a hang (stuck waiting for a peripheral)
[  3000] WDOG: all 3 workers alive after 200 ms (healthy windows: 16)
[  3500] WDOG: TIMEOUT after 500 ms, bits seen 0x05 of 0x07
[  3500] WDOG:   missing: worker 1 COMMS (bit 0x02)
[  4000] WDOG: TIMEOUT after 500 ms, bits seen 0x05 of 0x07
[  4000] WDOG:   missing: worker 1 COMMS (bit 0x02)
```

Patterns to look for:

- The first window ends at once. All three workers set their bit when they first run.
- Healthy windows end as soon as the slowest worker (LOGGER, 200 ms) has reported, so mostly 150 to 200 ms. The watchdog does not wait the full 500 ms when everything is fine.
- After COMMS hangs, every window times out at exactly 500 ms, `bits seen` is `0x05` (binary 101: bits 0 and 2), and COMMS is named. The tick of the first TIMEOUT depends on where the window started.
- Set `WORKER_TO_HANG` to `-1`: only healthy windows, forever.

## Check yourself

1. What would go wrong if you used `xClearOnExit = pdFALSE` and never cleared the bits?
2. What would go wrong if, after a timeout, you did **not** call `xEventGroupClearBits()`? (Hint: what if COMMS was only slow, not dead?)
3. The watchdog clears **all** bits after a timeout. A worker could set its bit just before the clear. Does that cause a false alarm in the next window? Why not?
4. Why does the watchdog run at a **higher** priority than the workers? What would happen with a lower one if a worker got stuck in a busy loop instead of a blocking call?
5. A worker that is stuck in an endless **busy loop** at priority 2 would also starve the other workers. What does the watchdog report then?
6. On real hardware, where exactly do you kick the IWDG, and how do you pick its timeout compared with the 500 ms window?

## Common mistakes

- **Kicking the hardware watchdog from a timer interrupt or from every task.** It then proves nothing. Kick it in exactly one place, after checking that everyone is alive.
- **Waiting for ANY instead of ALL** (`xWaitForAllBits = pdFALSE`).
- **Assuming clear-on-exit also happens on timeout.** It does not (see above).
- **A window shorter than the slowest task's period** (plus its worst-case jitter). You get false alarms.
- **`xEventGroupSetBits()` in an ISR.** Not allowed. There is `xEventGroupSetBitsFromISR()`, but it defers the work to the timer service task (it needs `configUSE_TIMERS` and `INCLUDE_xTimerPendFunctionCall`), so it is slower than you might expect.
- **Using bits 24 to 31** with 32-bit ticks. They are reserved for the kernel.
- **Passing the address of a local variable as a task parameter.** Here the configs are a `static const` array, so they live forever. A local variable in `main()` can be gone (overwritten) by the time the task reads it.

## Read more

- Kernel book, chapter 9 "Event Groups" (includes task synchronisation with `xEventGroupSync()`): <https://github.com/FreeRTOS/FreeRTOS-Kernel-Book/blob/main/ch09.md>
- `xEventGroupWaitBits()`: <https://www.freertos.org/Documentation/02-Kernel/04-API-references/12-Event-groups-or-flags/04-xEventGroupWaitBits>
- The full parameter descriptions are also in the comments in `~/FreeRTOS-Kernel/include/event_groups.h`.
