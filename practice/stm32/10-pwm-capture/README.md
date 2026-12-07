# Project 10: PWM out, input capture in

One timer makes a PWM signal. A second timer measures its frequency and duty cycle, with one jumper wire between them. This is how you dim an LED, drive a motor or a servo, and how you read a fan's tach signal, an RC receiver or an encoder. Kata 05 (register fields), kata 06 (wrap-safe time), kata 10 (rounding) and project 04 (a counter that wraps) all come back.

```
 TIM1 ch4, PWM mode 1                              TIM2 ch1 + ch2, PWM input mode
 PSC, ARR -> frequency                              rising edge:  CCR1 = period, CNT = 0
 CCR4     -> duty                                   falling edge: CCR2 = high time
     |                                                  ^
   PE14 = D5 ============ one jumper wire ============ D3 = PA0

   ‾‾‾‾|_________|‾‾‾‾|_________|      high while CNT < CCR4
   |<- ARR+1  ->|
```

## The wiring

**One jumper wire from D5 to D3.** Both are on CN8, the 8-pin Arduino header marked D0..D7 (D3 is its pin 4, D5 its pin 6). Nothing else is needed. Unplug any Arduino shield first.

Why not the LEDs? PC2 and PC3 have no timer function on the STM32H735 (DS13313, alternate function table), so no timer can drive them. Instead, the given capture interrupt copies what it sees on D3 to the green LED. The LED breathes only when your PWM and your capture both work. To see the real PWM on an LED, put an LED and a 330 Ω resistor in series from D5 to GND.

## Part 1: PWM mode 1

The counter counts 0, 1, ... ARR, then back to 0. The pin is high while `CNT < CCR4`:

```
f    = 64 MHz / ((PSC + 1) * (ARR + 1))
duty = CCR4 / (ARR + 1)
```

`pwm_calc` picks PSC and ARR for a frequency. It uses the smallest PSC that fits, so ARR is as big as possible and the duty steps are as fine as possible. At 1 kHz that is PSC 0, ARR 63999: 64 000 steps.

PSC, ARR and CCR4 are **preloaded**. A write goes into a buffer, and the timer copies it at the next wrap. A new duty never cuts a period short. Without preload, setting CCR4 below the current count skips the compare, and the pin stays high for a whole extra period.

## Part 2: PWM input mode

TIM2 sends one pin, TI1, to two capture channels. IC1 captures on the rising edge, IC2 on the falling edge. In slave **reset mode**, the rising edge also restarts the counter at 0. So after each period, with no software at all:

- `CCR1` = ticks from rising edge to rising edge (the period)
- `CCR2` = ticks from rising edge to falling edge (the high time)

## Part 3: slow signals

TIM2 is a 32-bit timer, but here ARR = 0xFFFF makes it wrap every 1.024 ms, like the 16-bit timers most STM32 code uses. Anything slower than 977 Hz wraps inside one period. The given interrupt counts the wraps, and your `capture_extend` adds them in: `ticks = wraps * 65536 + CCR`.

The catch is the same as in project 04: a wrap and an edge can both be pending when the interrupt runs. Which came first? The CCR value tells you. The interrupt runs within microseconds, so a small CCR (< 0x8000) means the edge came just after the wrap, and a large one means just before.

## Part 4: no edges

At 0 % or 100 % the wire never changes. No edges means no interrupts, so the last result just sits in memory. `capture_compute` says "no signal" when the last rising edge is older than 200 ms, with kata 06's `(uint32_t)(now - last) > timeout`. It also clears its result, so a caller who ignores the return value gets 0 Hz, not a stale 1 kHz.

## What to write
In `exercise.c`:
- The maths, with no registers: `pwm_calc`, `pwm_duty_to_ccr`, `capture_extend`, `capture_compute`.
- The registers: `pwm_init`, `pwm_set` (TIM1) and `capture_init` (TIM2).

The registers and pictures are in `pwm_capture.h`. The clocks, the pins and the interrupt are given in `timers.c`. Read the interrupt: it calls your `capture_extend`.

## Run the maths on the laptop first

The maths half of `exercise.c` builds with the laptop's gcc, no board needed (laptop, in this folder):

```bash
make host
```

`make host-solution` runs the same checks on the model answer. The board runs these checks too, so get them passing here first.

## Run on the board

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

The run takes about a second. Without the wire, the maths and register checks still pass, but the measurements fail. When everything works:

```
######## Project 10 - PWM and input capture

== pwm_calc: PSC and ARR for a frequency (64 MHz timer clock)
  PASS  1 kHz: PSC 0, ARR 63999
  ...
== PWM on TIM1 channel 4: pwm_init(1000 Hz, 25 %)
  ...
  PASS  BDTR: MOE (TIM1 is an advanced timer: no MOE, no output)
  PASS  PE14 (D5) is HIGH 25 % of the time (polled for 20 ms, per mille)
  ...
== Measured by TIM2 (frequency +-1 %, duty +-5 per mille)
  PASS  1 kHz 25 %: frequency (Hz)
  ...
== 0 % and 100 %: no edges, so "no signal", not the last value
  ...
79 of 79 checks passed - all good.

Now breathing: 1 kHz, duty 0 -> 100 -> 0 % every 4 s. ...
```

After that, the green LED breathes, and the measured frequency and duty are printed every second.

This project has been compiled, but not run on a board yet. If a check fails with `make flash-solution`, the bug is in the kit: paste the output.

## Traps
- **No `MOE`**: TIM1 and TIM8 are advanced timers, made for motors. Their outputs stay off until `BDTR.MOE = 1`, however right the rest is. ST's HAL sets it inside `HAL_TIM_PWM_Start`, so many people never learn it exists.
- **100 % as `CCR4 = ARR`**: the pin goes low for one tick every period. Use `ARR + 1`. That is also why ARR stops at 0xFFFE: CCR4 is 16 bits, so `0xFFFF + 1` wouldn't fit.
- **Truncating instead of rounding**: 64 MHz / 7 kHz = 9142.86 ticks. Truncated to 9142, you get 7000.7 Hz; rounded to 9143, 6999.9 Hz. Add half the divisor before you divide (kata 10).
- **32-bit intermediates**: `high_ticks * 1000` overflows above 4.29 million ticks (67 ms at 64 MHz). `timer_hz + div / 2` overflows for a fast clock. Do them in `uint64_t`.
- **No `URS`**: in reset mode, every rising edge is also an "update". Without `URS = 1` it sets UIF, the interrupt counts a wrap that never happened, and every period comes out 65 536 ticks too long.
- **`CCxS` written while `CCxE = 1`**: the write is ignored, and the channel stays an output. Write CCER = 0 first.
- **A stale result**: at 0 % or 100 % no interrupt runs. Code that only checks "have I ever measured?" prints 1 kHz forever.
- **`now > last + timeout`** instead of `(uint32_t)(now - last) > timeout`: wrong near the 32-bit wrap of `tick_ms()` (kata 06).

## Check yourself
1. At 20 kHz, the interrupt runs 40 000 times a second. Above 977 Hz no wraps happen inside a period. How could you measure fast signals with no interrupt at all? (Hint: what do CCR1 and CCR2 hold at any moment?)
2. Instead of counting wraps, you could raise TIM2's PSC. What do you gain, and what do you lose? Which signals would still need the wrap count?
3. With ARR = 0xFFFFFFFF (TIM2's real 32 bits), how slow a signal fits without a wrap? Would `capture_extend` still be needed?
4. `pwm_set` writes PSC, ARR and CCR4 one after the other. What happens if the wrap comes between two of those writes? How would you stop it? (Hint: `UDIS` in `CR1`.) And with preload off?
5. The slowest signal this reports is 5 Hz, set by `CAPTURE_TIMEOUT_MS`. What is the trade-off between a long and a short timeout?
6. A 1 MHz signal with 0.5 % duty has a high time of 5 ns. Can this capture see it? What sets the limit? (Hint: the input filter, `ICxF`, and the 64 MHz clock.)

## References
- RM0468: "Advanced-control timers (TIM1/TIM8)": PWM mode, preload, BDTR and MOE. "General-purpose timers (TIM2/TIM3/...)": input capture, PWM input mode, slave mode controller (SMCR), URS.
- RM0468: "Reset and Clock Control": the timer kernel clock (TIMPRE).
- DS13313, STM32H735xG datasheet: alternate function tables (PE14 AF1 = TIM1_CH4, PA0 AF1 = TIM2_CH1).
- UM2679, STM32H735G-DK user manual: the Arduino connectors (CN8 = D0..D7).
- ST's STM32CubeH7, `Projects/STM32H735G-DK/Examples/TIM/TIM_DMABurst/readme.txt`: "PA.0 (pin 4 in CN8 connector)".
- Kata 05 (register fields), kata 06 (wrap-safe time), kata 10 (rounding), project 04 (the pending wrap).
