# Project 01: blinky, from registers up

**Start here:** [`visual/gpio-tick.html`](../../visual/gpio-tick.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

The "hello world" of microcontrollers, without any library: turn the clock of a GPIO port on, make two pins outputs, drive them, and count milliseconds with the core's SysTick timer. Katas 05 (register fields), 06 (wrap-safe timing) and 14 (startup) on a real chip.

```
 RCC->AHB4ENR.GPIOCEN = 1     the port's clock: without it, writes do nothing
        |
 GPIOC->MODER  [.. 11 11 | 01 01 | 11 11]   pins 3, 2 = 01 (output)
        |                  ^PC3 ^PC2
 GPIOC->BSRR   write 1 << 3        -> PC3 HIGH -> green LED off (active low)
               write 1 << (3+16)   -> PC3 LOW  -> green LED on

 SysTick: 63999 ... 0 (at 64 MHz) -> SysTick_Handler() -> g_tick_ms++   every 1 ms
```

**Why BSRR and not `ODR |= ...`?** A read-modify-write of `ODR` can lose a change if an interrupt writes the same port between the read and the write (kata 12). A write to `BSRR` changes only the pins whose bits are 1, in one bus write, with no read.

## Before you start
Do the one-time setup in the [track README](../README.md): tools, `dialout` group, `make vendor`.

## What to write
In `exercise.c`: `led_init`, `led_set`, `led_toggle`, `SysTick_Handler`, `tick_init`, `tick_ms`, `tick_wait_ms`, `every_init` and `every_due`. The registers and the timing picture are in `blinky.h`.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run

Terminal 1 (laptop), the serial port, left open:

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

With the starter code you'll see `FAIL` lines and no blinking. When everything works:

```
######## Project 01 - blinky

== LEDs: GPIOC->MODER (2 bits per pin) and the pin levels
  PASS  PC3 (green) mode is 01 = output
  ...
== SysTick: a 1 ms tick (timed against the CPU cycle counter)
  PASS  SysTick->LOAD = 64 MHz / 1000 - 1
  PASS  ticks counted in exactly 1 s of CPU cycles
  ...
== every_due with the tick frozen: wrap and drift
  ...
22 of 22 checks passed - all good.

Now blinking the green LED at 1 Hz. Red stays on if a check failed.
```

Press RESET on the board to run the checks again.

## What was tested
- `exercise.c` (the starter) and `solution.c` compile with `arm-none-eabi-gcc` 13.2 without warnings. **Neither has run on the board yet.**
- `example.c` (the program on the page) runs on the laptop with `make example`: `example.h` is a pretend chip, with plain variables for the registers. The same `example.c` also compiles against ST's header, and its SysTick part ran on an emulated Cortex-M7 (QEMU). The port has only been pretended.

## How the checks work
- The LED checks read `MODER` and `ODR` back after each of your calls.
- The tick is timed against `DWT->CYCCNT`, a counter that the CPU increments every clock cycle, with no interrupt involved.
- For `every_due`, `main.c` turns off the SysTick interrupt and writes `g_tick_ms` itself, like kata 06's fake `HAL_GetTick()`. That's how it tests the wrap from `0xFFFFFFFF` to 0 in a millisecond instead of waiting 49.7 days.

## Traps
- **Forgetting the clock** (`RCC->AHB4ENR`): the GPIO registers ignore your writes, and the checks read back 0 or the reset value.
- **`MODER = 0x50`** instead of clearing and setting two fields: every other pin of port C changes mode.
- **LEDs are active low**: "on" means writing the pin LOW (`1 << (pin + 16)` in `BSRR`).
- **`LOAD = 64000`**: SysTick counts LOAD..0, which is LOAD + 1 steps, so the tick is slightly slow.
- **`g_tick_ms` not `volatile`**: at `-O1`, a loop like `tick_wait_ms` may read it once and wait forever.
- **`now >= start + period`** in `every_due`: fires at once near the wrap (kata 06).

## Check yourself
1. What does `(void)RCC->AHB4ENR;` after enabling the clock do, and why might the first access to the port fail without it? (Hint: RM0468, "Peripheral clock enable", and the bus write buffers.)
2. `led_toggle` reads `ODR`, decides, and writes `BSRR`. Is it safe if an interrupt toggles the same LED between the read and the write? What would make it safe?
3. SysTick counts at 64 MHz. What is the largest `LOAD` value, and the longest tick period it allows? (SysTick is 24 bits.)
4. The main loop calls `every_due` millions of times per second. On a battery product, what would you do instead? (Hint: `__WFI()`.)
5. Look at `build/exercise.map` and find `g_tick_ms`. Which section is it in, and at which address? Does that match kata 14?

## References
- RM0468: "General-purpose I/Os (GPIO)" (MODER, ODR, BSRR) and "Reset and Clock Control (RCC)" (AHB4ENR).
- PM0253: "SysTick timer (STK)".
- UM2679: "LEDs" (LD1 green, LD2 red).
