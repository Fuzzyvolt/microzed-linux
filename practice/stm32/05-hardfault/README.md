# Project 05: HardFault, or what to do when it crashes

**Start here:** [`visual/hardfault.html`](../../visual/hardfault.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

On Linux a bad pointer gives you "Segmentation fault" and a core dump. On a microcontroller you get nothing: the board just stops. Unless you write a fault handler that says what happened and where. This is kata 13 (bug hunting) and kata 14 (the stack) on the chip.

```
 bad instruction ──> CPU pushes 8 registers ──> HardFault_Handler (faults.c, given)
                     r0 r1 r2 r3 r12 lr pc xpsr        │ finds them on the stack
                                     ^^                v
                          the crashing instruction   fault_capture()  you
                                                     fault_name()     you
                                                     fault_print()    you
                                                       │
 laptop: arm-none-eabi-addr2line -f -e build/exercise.elf 0x08000412
         -> trigger_undefined   .../faults.c:119
```

The CPU's fault registers tell you *why*. The stacked `pc` tells you *where*. `addr2line` turns that address into a file and line.

## How the checks crash and carry on
`main.c` makes four real faults. The given handler changes the stacked `pc` so that, when the handler returns, the CPU continues in `fault_try()` instead of at the crash. It's a 10-line `setjmp`/`longjmp` (read `faults.c`). Real firmware doesn't do this: it logs and resets.

## What to write
In `exercise.c`:
- `fault_capture`: copy the frame and the fault registers into a struct.
- `fault_name`: turn the CFSR bits into a name, in the order given in `hardfault.h`.
- `fault_print`: the report on the UART. Its layout is up to you.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

`example.c` is the page's example, a tiny profiler that reads the same 8 words. Run it on the laptop with `make example`: `example.h` plays the chip.

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

After the checks you get a menu. Press `1` in picocom: the board stops with your report and the red LED. Copy the `pc` from the report, then run this on the laptop, in this folder (with your own address):

```bash
arm-none-eabi-addr2line -f -e build/exercise.elf 0x08000ED0
```

Press the black RESET button and try 2, 3 and 4. For 2, look at `lr` too: `pc` is 0, but `lr` says who made the call.

## gdb on a crashed board
Terminal 2 (laptop), in this folder: start openocd, which talks to the ST-LINK. Leave it running.

```bash
make openocd
```

Terminal 3 (laptop), in this folder:

```bash
make gdb
```

`make gdb` loads the program, restarts the board and stops at `main`. Type `continue`, wait for the menu, and press `1` in picocom. Then Ctrl-C in gdb, and try:

```
bt
info registers
print/x g_fault
```

gdb understands Cortex-M exception frames: `bt` goes through the handler and back to the crashing function. `print/x g_fault` shows what your `fault_capture` saved.

## A watchpoint (menu 5)
Menu 5 sets a name, and `speed` changes from 1500 to 1280. Nobody wrote to `speed`. Find out who did, with the CPU's watchpoint hardware (DWT, as in project 01). With openocd running (terminal 2), start `make gdb` in terminal 3. When it stops at `main`, type:

```
watch g_settings.speed
continue
```

Press `5` in picocom. gdb stops on the line that changed `speed`, inside `set_name`. Find the bug and fix it in `main.c`. (Kata 13 found this kind of bug with valgrind. There's no valgrind here, but there is a watchpoint.)

## Menu 6: a NULL write that doesn't fail
On Linux, address 0 is unmapped and `*NULL = x` crashes. On this chip, address 0 is ITCM RAM, so the write just works and corrupts whatever is there. To make NULL fault you'd set up the MPU (Memory Protection Unit) with a no-access region at 0. Most RTOSes can do that for you.

## Traps
- **Writing the handler in plain C** (no assembly): by the time your C code runs, the compiler has already pushed more onto the stack, and `frame` points to the wrong place. That's why the entry in `faults.c` is 5 instructions of assembly.
- **Reading BFAR or MMFAR without checking `...VALID`**: they may hold an address from an older fault.
- **Trusting the `pc` of an imprecise BusFault**: a buffered write fails a few instructions later, so the `pc` is past the culprit.
- **`printf` in the handler**: it uses the heap and the stack, which may be what broke. `uart_puts` with polling is safe.
- **Forgetting `-g`**: then `addr2line` gives `??`. The Makefile builds with `-g3`.

## Check yourself
1. The divide by zero faulted only because `fault_traps_init()` set `DIV_0_TRP`. What does `7 / 0` give without it? Is that better or worse?
2. All four faults became a HardFault (`HFSR.FORCED`). Set `SCB->SHCSR |= SCB_SHCSR_USGFAULTENA_Msk` and they'd go to `UsageFault_Handler` instead. Why would you want separate handlers?
3. What happens if the stack overflows and the CPU can't even push the 8-word frame? Which bit would you see in CFSR? (Project 06.)
4. In a product, what should the handler do after the report? Ideas: save the report in RAM that survives a reset (`.noinit`), then `NVIC_SystemReset()`, and print it at the next boot.
5. Why is `lr` odd (bit 0 set) in the report?

## What was tested
**Nothing here has run on the board yet.** What was done instead, with `arm-none-eabi-gcc` 13.2 and QEMU 8.2's emulated Cortex-M7:
- `main.c`, `faults.c` and `common/startup.c` ran on the emulator with a complete `exercise.c` (written from the header, not the model solution) and a stand-in for the LEDs and the serial port. All 31 checks passed, and menu 1 to 4 stopped in the handler. Menu 5 and 6 weren't tried. The model solution wasn't run.
- `example.c` ran on the laptop, compiles without warnings against ST's header, and ran on the emulator too.
- Not tried: `make flash`, openocd, gdb on the real chip, and an imprecise BusFault (the emulator reported a bad write as precise too).

## References
- PM0253 (Cortex-M7 programming manual): "Fault handling", "Configurable fault status register", "HardFault status register", "Exception entry and return".
- ARM application note AN209, "Using Cortex-M3/M4/M7 Fault Exceptions".
- Memfault's "How to debug a HardFault on an ARM Cortex-M MCU" (interrupt.memfault.com).
- Kata 13 (addr2line, watchpoints) and kata 14 (the stack).
