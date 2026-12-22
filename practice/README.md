# Practice kit: embedded C, embedded Linux, FreeRTOS, STM32

Write real code, run it against tests, then compare it with a model solution. There are four parts. Don't do them one after the other: start with the [short path](#short-path-24-exercises) below, which mixes them.

| Part | Folder | Runs on | What it covers |
|---|---|---|---|
| 1 | [`c-katas/`](c-katas/) | Mint laptop (gcc, make) | 00: a warm-up on pointers, structs and `volatile`. 01–07: ring buffer, byte order, CRC-16/CRC-32, frame check, register fields, tick timers and debounce, non-blocking state machine. 08–11: firmware image check and A/B rollback, Modbus RTU, fixed-point sensor maths, partial `read()`/`write()`. 12–14: data shared with an interrupt (critical sections, 64-bit timer read, C11 atomics), bug hunt with strace/gdb/valgrind/addr2line, startup code and memory sections. 15–16: struct padding, packing, unions and a function-pointer command table; settings in flash that survive a power cut. 17: interrupt priorities |
| 2 | [`linux/`](linux/README.md) | MicroZed (cross-compiled on the laptop) | XADC through IIO sysfs, libgpiod and `poll()` on edges, BusyBox init script and respawn, misc character driver, platform driver and device tree, button interrupt with blocking `read()`, `poll()` and `ioctl()`, a TCP server with threads, and a check of the boot files |
| 3 | [`freertos/`](freertos/README.md) | Mint laptop (FreeRTOS POSIX simulator) | tasks, queue from an ISR, mutex, task notification, delay-until, event-group watchdog |
| 4 | [`stm32/`](stm32/README.md) | STM32H735G-DK board (bare metal, built on the laptop) | 01–06: LEDs and the SysTick tick, button debounce, UART receive interrupt, data shared with an interrupt, HardFault handler, stack painting. 07–11: ADC with DMA and the D-cache, I²C, flash driver with reset cause and watchdog, PWM and input capture, a bootloader. Registers only, no HAL |

Each exercise folder holds:
- a header or README with the concept and a small diagram
- a lesson, for the warm-up and the 24 exercises of the short path: the topic explained from zero, with a complete program (`example.c`) to run and change. Each lesson is one interactive page in [`visual/`](visual/README.md): picture, code, questions and hints.
- `exercise.c` (or a starter file) with `TODO`s. It compiles as it is, and the tests fail until you fill it in.
- hints, for the short path's exercises: on the lesson page, under "Your turn". First a nudge for each part, then the detailed steps. There, the `TODO`s only say what the code must do. In the other exercises the `TODO`s still list the steps.
- the tests, or an expected-output section for the Linux and FreeRTOS parts. The STM32 projects run their checks on the board and print `PASS`/`FAIL` over the serial port.
- `solution.c` (or `solution/`), the model answer, in the same folder. Don't open it until you are done or stuck.

## New to a topic? See it first, then write it

You can't write code for something you've never seen. Go up these steps, one topic at a time:

1. **See it.** Open the exercise's lesson page (its `README.md` has the link), and go through the tabs from left to right. It explains the problem and walks through a small, complete program (`example.c`) that uses the same idea for something else.
2. **Predict it.** Say what the program will print, then run it: `make example` for C and STM32 (both on the laptop, no board needed), `make EX=01-tasks example` for FreeRTOS, `make push-example` for Linux (on the board; Linux 01, 07 and 08 also have `make example`). A wrong guess shows you exactly what to reread.
3. **Change it.** Do the lesson's small edits. Break it on purpose.
4. **Write it.** Close the example and do the exercise. Stuck? Take one hint at a time, from the page.
5. **Still stuck?** Read `solution.c`, understand every line, close it, and write your own version from an empty starter. That's learning too, as long as you don't copy.
6. **Again after a week**, from the starter, without looking. Begin with the page's Recap (under “Your turn”): the key lines, whose meanings you can hide, and the rules.

Every exercise of the short path has a lesson. Open [`visual/index.html`](visual/index.html) in a browser: it lists them in order and remembers where you stopped. For any other exercise, ask Claude: "Teach me STM32 02 first, I've never seen this." You get the same thing in chat: the idea, a different example to read and change, and then the exercise.

## Short path: 24 exercises

Start here. These 24 of the 42 exercises cover the core: C on hardware, interrupts, debugging, an RTOS, and Linux from a normal program down to a driver.

First, **C kata 00**: a warm-up on pointers, structs and `volatile`, which every exercise uses. You know them already? Answer five of its Predict questions in a row, and skip it.

1. **C katas 01, 05, 13, 06, 07**: ring buffer, register fields, the debugging tools, tick timers, state machine.
2. **STM32 01**: LEDs and the tick. Katas 05 and 06 on a real chip.
3. **C kata 12**: data shared with an interrupt.
4. **STM32 03, 05, 07, 08**: UART receive interrupt, HardFault handler, ADC with DMA and the cache, I²C. For 03, copy your ring buffer from kata 01. For 07's maths, read kata 10's README first.
5. **FreeRTOS 01–02**: tasks, queue from an ISR.
6. **C kata 17**: interrupt priorities, and which interrupts may call FreeRTOS.
7. **FreeRTOS 03–04**: mutex, task notifications.
8. **Linux 01–02, 08, 03–07**: hardware from a normal program (a sensor through files, then pins), how Linux boots, starting a program at boot, and after that your own drivers: character driver, device tree, interrupt with `poll()` and `ioctl()`. At the end, a server that several computers can ask at the same time.

Before each new part (STM32, FreeRTOS, Linux), build and run one model solution. Much of the kit has not run on your hardware yet (see "What was tested where"), so this tells you whether the setup works before you debug your own code.

About a week after you finish an exercise, do it again from the starter file without looking at your old answer. Do the exercises that are not on this list when a project needs them.

## Full path

All 42 exercises, after the same warm-up (C kata 00). Each step builds on the ones before it. Within a part, the exercise numbers are already in a working order (04 uses 03's CRC, 07 uses 06's timers, 12 rebuilds 01's ring buffer).

1. **C katas 01–05 and 15**: ring buffer, byte order, CRC, frame check, register fields, structs and packing. The basics everything else uses.
2. **C kata 13**: bug hunt. It needs no other kata, and its tools (strace, gdb, valgrind, addr2line) help with every exercise after it.
3. **C katas 06–07**: tick timers, state machine.
4. **STM32 01–03**: LEDs and the tick, the button, UART receive. Katas 01, 05, 06 and 07 on a real chip with no OS. The one-time setup is in [`stm32/README.md`](stm32/README.md).
5. **Linux 01–02, 08, 03**: XADC, GPIO, the boot files, init script. No harder than the katas so far. The checks of 08 run on the laptop.
6. **C katas 08–11 and 16**: firmware image check, Modbus RTU, fixed point, partial I/O, settings in flash.
7. **C katas 12 and 14**: data shared with an interrupt; startup code, memory sections and stack painting.
8. **STM32 04–06**: the same three ideas on the chip, right after the katas: real interrupts, real crashes, the real stack. 05 also uses kata 13's addr2line and watchpoints.
9. **FreeRTOS 01–06**: tasks, queues, ISRs and mutexes follow directly from katas 06, 07 and 12, and kata 14's stack painting is what `uxTaskGetStackHighWaterMark` does. Do **C kata 17** (interrupt priorities) after FreeRTOS 02.
10. **Linux 04–06**: kernel modules, the device tree, then a driver with an interrupt, `poll()` and `ioctl()`. The biggest step in Linux. Then **Linux 07**, a server with threads and sockets. It needs only 01 and C kata 11, so you can also do it earlier; its checks run on the laptop.
11. **STM32 07–10**: ADC with DMA and the cache, I²C, flash and the watchdog, PWM and input capture. The everyday peripherals, on the chip you already know. Any order; 09 needs kata 16.
12. **STM32 11**: a bootloader. It closes the loop on kata 08 and uses kata 14 and project 06, so it comes last.

The STM32 projects have never run on a board, and the Linux drivers only on an emulated one (see "What was tested where"). Expect to report a failing check or two at steps 4, 8, 10, 11 and 12.

## Getting started (laptop)

```bash
cd ~/microzed-linux && git pull
```

Keep your answers off `main` by working on your own branch:

```bash
git switch -c my-answers
```

Run the first kata:

```bash
cd ~/microzed-linux/practice/c-katas/00-warm-up && make
```

## How to work one exercise

1. New topic? Do the lesson page first. Then read the header (`ring_buffer.h` and so on) and the folder's `README.md`.
2. Write `exercise.c`, then run `make`. Each check prints `PASS` or `FAIL` with what was expected and what came back, for example `FAIL  rb_get after wrap: expected 0x42, got 0x00`.
3. Fix the code until it prints `all good`. Don't edit the test.
   Stuck for more than 15 to 20 minutes? Read one hint (on the lesson page), then go back to your code. Open the steps only if that isn't enough.
4. Do the "Check yourself" questions out loud, as if in an interview.
5. Compare with the model answer: run `make diff`, or `diff -u exercise.c solution.c`. Your code doesn't have to match. Look for edge cases you missed.
6. Commit your answer on `my-answers`.

To do a kata again from scratch later, restore the starter file:

```bash
git restore --source=main exercise.c
```

### Useful make targets (C katas)

| Command | Where | Does |
|---|---|---|
| `make` | a kata folder | build your `exercise.c` with the tests and run them |
| `make example` | a kata folder with an `example.c` | build and run the lesson's worked example |
| `make solution` | a kata folder | the same with the model `solution.c` |
| `make diff` | a kata folder | show your code next to the model solution |
| `make` | `c-katas/` | run all katas against your code |
| `make solutions` | `c-katas/` | run all katas against the model solutions (checks that the kit itself works) |
| `make SAN=` | anywhere | build without the sanitizers (faster, but hides some bugs). Kata 12 also needs `TSAN=` |

On Linux, the katas build with AddressSanitizer and UndefinedBehaviorSanitizer (kata 12's queue test uses ThreadSanitizer instead, and kata 13 uses none, on purpose). A read past the end of a buffer, or a shift that overflows an `int`, then stops the test with a line number instead of passing by luck.

## Self-review checklist

Go through this before you run `make diff`, and again in an interview before you say "done":

- [ ] **Edge cases**: 0, 1, the maximum, exactly full, one too many. Empty input. A `NULL` or zero length, if the API allows it.
- [ ] **Unsigned arithmetic**: every `a - b` on `size_t` or `uint32_t`. Could `b > a`? Check before you subtract.
- [ ] **Wrap-around**: ring indices back to 0, and tick counters past 0xFFFFFFFF. Use `now - start >= period`, never `now >= start + period`.
- [ ] **Casts and shifts**: cast to the wider type *before* shifting (`(uint32_t)b << 24`). `(uint8_t)(x >> 8)`, not `(uint8_t)x >> 8`. No shift by 32.
- [ ] **Stored results**: every computed new value is written back (`rb->tail = next`, `start += period`).
- [ ] **volatile**: on variables shared with an ISR or another thread, and on hardware registers. Not as a replacement for a lock.
- [ ] **Return values**: every function's return is checked, and every path returns something. Kernel code returns the byte count or a negative `-Exxx`.
- [ ] **Read-modify-write**: clear, then set. One read and one write. Is it safe if an ISR touches the same register?
- [ ] **No blocking where it is not allowed**: no waiting in an ISR, a state machine step or a kernel spinlock.
- [ ] **One-pass trace**: run your code by hand once with the smallest interesting input (for example a 2-byte frame, or the tick at 0xFFFFFFF0).
- [ ] **Answer the question asked**: reread the TODO or the question before explaining your code.

## Sources (read these alongside; the exercises are original)

- Bootlin free training materials, slides and labs: [Embedded Linux](https://bootlin.com/training/embedded-linux/), [Linux kernel and driver development](https://bootlin.com/training/kernel/) (bootlin.com/training)
- Linux kernel documentation: [docs.kernel.org](https://docs.kernel.org/)
- libgpiod: [libgpiod.readthedocs.io](https://libgpiod.readthedocs.io/) (v2). The board has v1; see `linux/02-gpio-libgpiod/README.md`.
- FreeRTOS: [Mastering the FreeRTOS Real Time Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel-Book) (free book) and the API reference on freertos.org (Documentation → Kernel → API reference). Each exercise README links the pages it uses.
- ST HAL: UM1725 (STM32F4 HAL and LL drivers description) on st.com, for `HAL_GetTick`, `MODIFY_REG`, BSRR
- CRC parameters and check values: [CRC catalogue](https://reveng.sourceforge.io/crc-catalogue/)

## What was tested where

- **C katas**: every model solution passes its tests with `-Wall -Wextra -Wconversion` and no warnings. This was checked with gcc 16 (MSYS2, Windows) and with gcc 9 on Ubuntu 20.04 (WSL) with ASan and UBSan. 56 deliberately injected classic bugs were each caught by the tests with a clear message: 24 in katas 01–07 and 32 in katas 08–11. They include a forgotten `rb->tail = next`, cast before shift, `len - 2` underflow, `now >= start + period`, a Modbus CRC in the wrong byte order, a 32-bit overflow in calibration, and a partial write that doesn't advance the buffer.
- **Lessons** (added 2026-12-21, katas 01, 05, 06, 07, 12, 13): gcc 13.3 on Ubuntu 24.04. The examples build without warnings, and the outputs, the answers to the "change it" questions and kata 13's gdb steps were run.
- **C warm-up** (kata 00 and its lesson, added 2026-12-22): the model solution passes with gcc 13 and both sanitizers, and 12 typical mistakes, put in one at a time, each made the tests fail. The walkthrough was compared with `example.c` in gdb: the same lines in the same order. The bugs under “Break it” were run on a PC; for the STM32 the code was only compiled. The page was checked like the other lessons, in Chromium only.
- **Visual lessons for the C katas** (added 2026-12-21, katas 01, 05, 06, 07, 12, 13): each code walkthrough was compared with the compiled `example.c` stepped in gdb: the same lines in the same order (kata 01's loop lines were left out) and the same values. The pages were run in Chromium at phone and laptop width, the results were computed a second time outside the page, and at least 60 Predict questions per page were answered by a script. The tool output on kata 13's page was recorded from the real tools on Ubuntu 24.04. Not tried in Safari, in Firefox or on a real phone, and that goes for the main page (`visual/index.html`) too. The remarks about real microcontrollers were not tried on a board.
- **Visual lessons for STM32, FreeRTOS and Linux** (added 2026-12-21, the other 12 exercises of the short path): checked in the same way, with each example run where it belongs. FreeRTOS: the real kernel V11.3.3 in the POSIX simulator. Linux: Linux 6.12.70 on an emulated 32-bit ARM board (QEMU). STM32: a pretend chip on the laptop, and the same code compiled against ST's CMSIS headers. Project 05's page and example also ran on an emulated Cortex-M7 (QEMU), and so did its 31 checks, with an answer written from the header; menu 5 and 6 were not tried. **Nothing ran on a real board.** Each page says what was emulated or pretended.
- **Hints split** (2026-12-21): in 17 starters the detailed `TODO` steps moved to `HINTS.md`, and later to the lesson pages. Only comments changed in the starters: the code is the same as before with the comments removed.
- **Katas 12–14** (added 2026-12-05): checked with gcc 13.3 on Ubuntu 24.04 (x86_64) with the sanitizers. 27 more injected bugs (13, 5 and 9) were each caught, for example a critical section with `irq_enable()` that breaks nesting, a 64-bit timer read without the retry, publishing the queue index before the data (reported by ThreadSanitizer), and `<=` on the linker's end symbols. Kata 13's tool steps (strace, the gdb watchpoint, valgrind, addr2line) were run as written in its README. Its "on the board" notes were not tested: strace, gdb and valgrind are not in the board's Buildroot config yet.
- **STM32 track** (added 2026-12-07): all six projects, exercise and solution, build with `arm-none-eabi-gcc` 13.2 (`-Wall -Wextra -Wconversion`) and no warnings, against ST's CMSIS headers. The vector table, the fault handler entry and the trigger functions were checked in the disassembly. The pure-logic checks of projects 01, 02, 03 and 05 (timers, debounce, presses, ring buffer, line editor, fault names: 70 checks) also pass when compiled for the laptop. **Nothing has run on the board yet**: if a check fails with `make flash-solution`, it's a bug in the kit, so paste the output.
- **Katas 15–16** (added 2026-12-07): gcc 13.3 on Ubuntu 24.04 (x86_64) with the sanitizers, no warnings: 83 and 140 checks. 26 injected bugs (12 and 14) were each caught, for example `memcpy` of a struct onto the wire, a dispatch bounds check with `>` instead of `>=`, choosing the newest record by position instead of sequence number, and erasing the sector that holds the last good record. Kata 16's fake flash fails the test on any flash rule break (a 1 written over a 0, a flash word programmed twice) and cuts the power mid-write.
- **STM32 07–11** (added 2026-12-07): exercise and solution build with no warnings, like 01–06. Laptop checks: 07's maths, DMA bookkeeping and register set-up against fake registers (55 checks, 15 injected bugs caught; the harness is not in the kit), 08's driver against a simulated I²C peripheral (79 checks, not in the kit), 09's reset-cause decoding (`make host`, 9 checks), 10's PSC/ARR and capture maths (`make host`, 36 checks, 19 injected bugs caught), 11's image wrapping and slot check (`make test`, 45 checks, 11 injected bugs caught). The memory placement (07's DMA buffer in AXI SRAM, 11's vector tables at the slot addresses) was checked in the map files. st.com was not reachable, so register facts come from ST's CMSIS headers and HAL source rather than RM0468; each README lists what to check. **Not run on a board.**
- **Linux 06** (added 2026-12-07): starter and solution build with `W=1 -Werror` against Linux 6.8 for 32-bit ARM (`multi_v7_defconfig`) and x86 6.8/6.17 headers, and `sparse` is clean. The solution was run in QEMU (x86_64, lockdep on) with a simulated GPIO line: all 10 selftest checks pass with no lock warnings. Not run on the MicroZed or against its 6.12 kernel.
- **Linux 04–06 on ARM** (2026-12-21): the starters and the model solutions build against Linux 6.12.70 for 32-bit ARM with Ubuntu's gcc 13.3, and the solutions behave as their READMEs say on an emulated ARM board (QEMU). Not built with Buildroot's compiler and kernel tree, and not run on the MicroZed.
- **FreeRTOS 01–06** (2026-12-21): the starters and the model solutions build with gcc 13.3 against FreeRTOS V11.3.3 and run in the POSIX simulator on Ubuntu 24.04. The solutions print what the READMEs show, apart from a tick or two. Not tried on Linux Mint.
- **Kata 17 and its lesson** (interrupt priorities, added 2026-12-22): gcc 13.3 on Ubuntu 24.04 with the sanitizers, no warnings: 38 checks, and 11 injected bugs were each caught. The page was checked like the other visual lessons, in Chromium only, with 150 Predict questions. `example.c` printed the same on an emulated Cortex-M4 (QEMU) with the real NVIC registers. That a wrong priority damages a queue was tried there too, with the real FreeRTOS V11.3.3: wrong numbers in 18 of 19 runs with priority 0, 1 or 4, in none of 12 with 5 or 6. That emulator keeps all 8 priority bits, so the 4 bits of an STM32 were not tried. Not run on a board.
- **Linux 01 and 02 and their lessons** (added 2026-12-22): starters, solutions and examples built for 32-bit ARM with Ubuntu's gcc 13.3 and no warnings from the solutions and examples, and run on an emulated Zynq board (QEMU) with Linux 6.8: 01 with the kernel's real XADC driver (the emulated sensor always gives 0, so real numbers were only tried with the fake tree), 02 with libgpiod 1.6.3 and simulated pins. The page's claims were measured there: which file fails to open, the 16 events in the queue, “busy”, and `poll` without reading the event. The pages were checked like the other lessons, in Chromium only, with 150 Predict questions each. Not run on the MicroZed.
- **Linux 03 and its lesson** (added 2026-12-22): the solution and the example ran on the emulated Zynq board with BusyBox 1.37.0 as the first process, built with the settings, patches and start scripts of Buildroot 2026.02.x. Also measured there: restart after a crash (about 1 s), 3 log lines a second from a program that fails at once, a boot that hangs without `-b`, a stale pid file, and a slow stop with plain `sleep`. Scripts written only from the page's hints work too. The example's lines were compared with the page in bash. The page was checked like the other lessons, in Chromium only, with 150 Predict questions. Not run on the MicroZed.
- **Linux 07 and its lesson** (threads and sockets, added 2026-12-22): gcc 13.3 on Ubuntu 24.04, no warnings: 35 checks with AddressSanitizer and 7 with ThreadSanitizer, and 26 injected bugs were each caught. The checks, the server and the example also ran on the emulated Zynq board (Linux 6.8, one core). Measured there: no new client after 378 quiet ones, 500 with a time limit, and a server without `MSG_NOSIGNAL` that ended with SIGPIPE. The example was traced with gdb and compared with the page. The page was checked like the other lessons, in Chromium only, with 150 Predict questions. Not run on the MicroZed or over a real network.
- **Linux 08 and its lesson** (how Linux boots, added 2026-12-22): gcc 13.3 on Ubuntu 24.04 with the sanitizers, no warnings: 65 checks, one of them with a file made by U-Boot's own `mkimage`, and 30 injected bugs were each caught. The chain ran on the emulated Zynq board from the SPL to the login, with U-Boot 2025.01 built for the MicroZed, Linux 6.8 and BusyBox 1.37.0. The SPL was told that the jumpers are on SD, because the emulator can't set them. Also run there: booting by hand with the example as the first process, a missing `u-boot.img`, a missing or damaged `uImage` and `system.dtb`, wrong and missing `root=`, no `rootwait`, and an init that ends. The page's messages come from these runs, apart from the silent board without `boot.bin` and the damaged partition 2, which is from the user's own notes. The update on the page is made up. The example was traced and compared with the page. The page was checked like the other lessons, in Chromium only, with 150 Predict questions. Not run on the MicroZed, nor with AMD's versions of U-Boot and Linux.
