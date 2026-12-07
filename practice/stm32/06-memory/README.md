# Project 06: where things live, and how much stack you use

Kata 14 on the chip. On Linux you rarely think about the stack: it's 8 MB and grows by itself. Here it's 8 KB, fixed, and when it overflows nothing stops it: it quietly writes over whatever is below. This project shows you the memory map, then measures the stack with "painting", the same trick FreeRTOS uses for `uxTaskGetStackHighWaterMark`.

```
 DTCM RAM
 0x20020000 _estack ┌────────────┐
                    │ in use     │  main, dig, dig, dig...
              SP -> ├────────────┤
                    │ DEADBEEF   │  never used (yet)
                    │ DEADBEEF   │  <- count these from the bottom
 0x2001E000 _sstack ├────────────┤
                    │ free       │  an overflow lands here, silently
            _ebss   ├────────────┤
                    │ .bss .data │  your globals: the next thing to get hit
 0x20000000         └────────────┘
```

## What to write
In `exercise.c`:
- Part 1, `where_is(p)`: which region an address is in, from the linker symbols (`_sdata`, `_ebss`...).
- Part 2, `stack_paint`, `stack_unused_bytes`, `stack_guard_ok`.

The rules and the picture are in `memory.h`. Before running, guess where each object in `main.c` lives. Two of them surprise most people.

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

It prints the memory map, runs the checks, then waits for keys. Press `1` to `9` in picocom: `dig()` recurses that many levels of about 1 KB each, and you get the new high-water mark. `8` or `9` overflows the 8 KB stack and the red LED comes on. Press `p` to paint again.

Compare the map with what the build printed. In this folder, on the laptop:

```bash
arm-none-eabi-nm -n build/exercise.elf
```

## Traps
- **Painting your own stack frame**: `stack_paint` runs on the stack too. Paint only below SP (minus a margin), or you overwrite your own return address.
- **Pointer comparisons between different objects** (`p < &_edata`): undefined in C, and the compiler may "know" the answer. Compare `uintptr_t` numbers.
- **`_sdata` instead of `&_sdata`**: the symbol's *value* is whatever word happens to be there. Its *address* is the edge of the region.
- **Off by one at the ends**: `_estack` itself is not in the stack. The checks test both edges.
- **Counting from the top**: paint is found at the bottom. Count up from `_sstack` and stop at the first used word.

## Check yourself
1. Why is `g_explicit_zero = 0` in `.bss` and not `.data`? What does that save, and where?
2. `dig()` fills its whole 1000-byte buffer. What would painting report if it only wrote the first byte? Why is the high-water mark "at least this much", never "exactly"?
3. Painting found the overflow only after it happened. An MPU region at `_sstack` with no access would fault the moment it happens. How would the fault look in your project 05 handler? (Hint: `MSTKERR` or `DACCVIOL`.)
4. Interrupt handlers use the same stack (MSP). If the main loop uses 7.5 KB and an interrupt fires, what happens? How would you size the stack for that?
5. `print_map` shows how big the free gap is. Would you rather move the stack down to `_ebss` (more room) or keep the gap? Which makes an overflow easier to notice?

## References
- The linker script, `common/stm32h735.ld`.
- PM0253: "Memory model" and "Memory protection unit".
- FreeRTOS: `uxTaskGetStackHighWaterMark` and `configCHECK_FOR_STACK_OVERFLOW` (on freertos.org, under Kernel > API reference). Same idea, per task.
- Kata 14 (startup and memory).
