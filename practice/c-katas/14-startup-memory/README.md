# Kata 14: before main(), memory sections, stack painting

On Linux, the kernel and the program loader set up memory before `main()` runs. On a microcontroller, or bare-metal code on the Zynq, *you* do it, in a few lines of startup code. This kata covers the three things to know:

1. What the startup code does between reset and `main()`.
2. Which section each kind of variable lives in, and what that costs in flash and RAM.
3. How to measure how much stack a program really uses.

## From reset to main() on a Cortex-M

```
 power on / reset
   |
   v  the CPU reads the vector table at address 0:
   |    word 0 = initial stack pointer, word 1 = address of Reset_Handler
 Reset_Handler            (startup_stm32xxx.s, assembly in ST's projects)
   |-- SystemInit()       clocks, flash wait states
   |-- copy .data         initial values: flash -> RAM      <- part 1
   |-- zero .bss                                            <- part 1
   |-- __libc_init_array  C++ constructors, __attribute__((constructor))
   v
 main()
```

The linker script says where everything goes and defines the symbols the startup code uses. This is from an STM32CubeIDE `.ld` file:

```
.data :
{
  . = ALIGN(4);
  _sdata = .;          /* start of .data in RAM */
  *(.data) *(.data*)
  . = ALIGN(4);
  _edata = .;          /* one past the end */
} >RAM AT> FLASH       /* runs in RAM, stored in FLASH */
_sidata = LOADADDR(.data);

.bss :
{
  _sbss = .;
  *(.bss) *(.bss*) *(COMMON)
  . = ALIGN(4);
  _ebss = .;
} >RAM                 /* only RAM: there is nothing to store */
```

`>RAM AT> FLASH` is the key line: `.data` has two addresses, one where it runs (RAM) and one where it is stored (flash).

## What to write
In `exercise.c`:
1. `c_startup`: copy `.data`, zero `.bss`. The test hands you fake flash and RAM.
2. `where_answers[]`: one answer per item in `where.c`, plus `section_in_flash[]` and `section_in_ram[]`. Answer them yourself first, then check with `make where` (below).
3. `stack_paint` and `stack_unused_words`.

The pictures are in `startup.h`.

## Run
```bash
make
```

To see where the compiler really put each item of `where.c`:

```bash
make where
```

It prints each symbol with its section (`.text`, `.rodata`, `.data`, `.bss`), the bytes in `.rodata`, and the section sizes. Stack and heap don't show up there: they only exist while the program runs.

## See it on real binaries

`size` prints the three numbers every firmware engineer watches: `text` (code and constants, in flash), `data` (in flash *and* RAM) and `bss` (RAM only).

**laptop** (in this folder, after `make`):

```bash
size test_exercise
```

The same for a program built for the board, with the Buildroot cross tools:

```bash
~/br-microzed/host/bin/arm-linux-size ~/microzed-linux/practice/linux/01-xadc-iio/xadc_read
```

(Build that exercise first if the file isn't there.) On an MCU: flash used = text + data, and RAM used = data + bss + stack + heap.

## Traps this kata tests
- `<=` instead of `<` on the end symbols: one word past the section is overwritten, often the first variable of the next section.
- Copying `edata - sdata` *bytes* with `memcpy`: pointer subtraction counts words, not bytes, so only a quarter of `.data` is copied.
- Zeroing from the wrong start symbol.
- Thinking `static int x = 0;` goes to `.data`: all-zero initial values go to `.bss`.
- Forgetting that `.data` costs flash *and* RAM.
- Counting every pattern word in the stack instead of stopping at the first used one.
- Painting one word past the end of the stack.

## Check yourself
1. `c_startup` must not use any global or static variable. Why? What would it read?
2. A board resets on a watchdog timeout. Does `.bss` get zeroed again? What if you want a variable that *survives* a reset, such as a crash counter? (Hint: a `.noinit` section.)
3. Why is a big `const` lookup table free in RAM, but the same table without `const` costs its size twice?
4. Your stack measurement says 40 of 256 words are unused, after a one-minute test. Is that safe to ship? What did the test probably not exercise? (Hint: the deepest interrupt nesting, error paths.)
5. The stack overflows into `.bss` on a Cortex-M without an MPU. What do you see? How do the FreeRTOS options `configCHECK_FOR_STACK_OVERFLOW` 1 and 2 detect it?
6. On the MicroZed under Linux, who does the `.data` copy and the `.bss` zeroing for a user program? (Hint: the ELF program headers, `readelf -l`.)

## References
- ST: the startup file (`startup_stm32f4xx.s`) and linker script (`STM32F4xxxx_FLASH.ld`) of any STM32CubeIDE project.
- GNU ld manual: [Output section LMA](https://sourceware.org/binutils/docs/ld/Output-Section-LMA.html) (`AT>`).
- FreeRTOS on freertos.org: `uxTaskGetStackHighWaterMark` (Documentation → Kernel → API reference → Task utilities) and "Stack usage and stack overflow checking" (Documentation → Kernel → Kernel features → Memory management).
- Xilinx Vitis bare-metal projects on the Zynq use the same ideas: see `lscript.ld` and the standalone BSP's `boot.S` / `xil-crt0.S`.
