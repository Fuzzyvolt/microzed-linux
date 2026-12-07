# Project 04: data shared with an interrupt

Kata 12 on the real chip. Two timer interrupts run all the time, and you write the main-loop code that reads what they write. `main.c` runs your code and the wrong versions side by side for a second each, and counts how often each one goes wrong.

```
 TIM6  20 000 x/s ──> TIM6_DAC_IRQHandler: g_stats.count++, .sum += 3, .max
                                               │
 main loop ── stats_take(&out) ────────────────┘  copy + reset, nothing in between

 TIM2  1 MHz, CNT 0..65535 ──wrap──> TIM2_IRQHandler: g_tim2_wraps++
                                               │
 main loop ── time64_us() = wraps * 65536 + CNT┘  never goes backwards
```

## Part 1: a critical section with PRIMASK

`stats_take` copies `g_stats` and resets it. If the interrupt runs between the copy and the reset, that sample is lost. If it runs in the middle of the copy, `count` and `sum` disagree (a "torn" snapshot).

On a Cortex-M the simplest fix is to switch interrupts off for those few instructions. PRIMASK is a 1-bit register: 1 means interrupts are held off (they wait, they aren't lost).

```c
uint32_t primask = __get_PRIMASK();  /* remember */
__disable_irq();                     /* PRIMASK = 1 */
/* copy and reset */
__set_PRIMASK(primask);              /* put back, don't just turn on */
```

## Part 2: 64-bit time from a 16-bit counter

`TIM2->CNT` counts microseconds and wraps every 65.536 ms. The ISR counts the wraps. The catch: the counter wraps first, and the ISR runs a little later. A read in that gap gets the new, small CNT with the old wraps, and time jumps back 65 ms.

```
 CNT:      65534  65535  0      1
 UIF:                    set ─────> cleared by the ISR
 wraps:    7      7      7      8
                         ^^^^^^ CNT new, wraps old
```

Kata 12's "read HI, LO, HI again" doesn't catch this: both HI reads see 7. The fix uses the hardware flag `UIF` in `TIM2->SR`, which is set at the exact moment of the wrap. Details in `isr_shared.h`.

## What to write
In `exercise.c`: `stats_take` and `time64_us`. The interrupts and the wrong versions are given in `timers.c`. Read it.

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

The run takes about 6 seconds. The `info` lines show how the wrong versions did. Their counts change from run to run, and the `kata 12` clock may show 0 on a lucky run: the gap is only a few CPU cycles, 15 times a second.

## Traps
- **`__enable_irq()` at the end** instead of restoring PRIMASK: it works until someone calls `stats_take` from code that already had interrupts off. The first check catches it.
- **`(uint64_t)(wraps << 16)`**: the shift happens in 32 bits first and loses the top 16 bits of `wraps`. Cast, then shift. The test doesn't run long enough to catch this (it fails after 65 536 wraps, about 72 minutes), so check your code by eye.
- **Clearing UIF in `time64_us`**: then the ISR never sees it, and that wrap is never counted. Reading the flag is fine; clearing it is the ISR's job.
- **Using `wraps + 1` without reading CNT again**: if the first CNT read happened just *before* the wrap (65535), you'd return a time 65 ms in the future.
- **A long critical section**: everything with interrupts off delays every interrupt. Copy, reset, done. No `uart_puts` inside.

## Check yourself
1. How long are interrupts off in your `stats_take`? Measure it with `cycles_now()` before and after. At 20 kHz, how much margin is that?
2. PRIMASK blocks *all* interrupts. `BASEPRI` blocks only those below a priority. When would you want that instead?
3. Could `stats_take` work with no critical section at all, using a different design? (Hint: two copies of the stats and an index the ISR switches, or kata 12's single writer / single reader rule.)
4. With two cores (the STM32H745 has an M7 and an M4), does PRIMASK on one core protect `g_stats`? What would you need?
5. TIM2 is really a 32-bit timer. With `ARR = 0xFFFFFFFF`, how long until it wraps? Would you still need the UIF trick?

## References
- RM0468: "General-purpose timers (TIM2/TIM3/...)" (CNT, ARR, SR UIF, DIER) and "Basic timers (TIM6/TIM7)".
- PM0253: "Core registers" (PRIMASK, BASEPRI) and "CPS" (cpsid / cpsie).
- Kata 12 (data shared with an interrupt).
