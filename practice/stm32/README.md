# STM32 track: the STM32H735G-DK

The C katas run on the laptop with a fake HAL. Here the same ideas run on a real microcontroller: an STM32H735 (Cortex-M7, 1 MB flash, 564 KB RAM) on ST's Discovery kit. There's no operating system: your code is the only thing running.

```
 laptop                                    STM32H735G-DK
 make        -> build/exercise.elf          
 make flash  -> OpenOCD --USB--> ST-LINK --SWD--> flash at 0x08000000
 picocom     <------ USB serial ------- ST-LINK <-- USART3 (PD8/PD9)
 make gdb    <-> OpenOCD <-> ST-LINK <-> CPU debug unit (breakpoints, watchpoints)
```

One USB cable does everything: the board's ST-LINK is a debugger, a flash programmer and a USB serial port in one.

## The projects

| # | Folder | You write | Builds on |
|---|---|---|---|
| 01 | `01-blinky/` | GPIO registers for the LEDs, the SysTick 1 ms tick, a periodic timer | katas 05, 06, 14 |
| 02 | `02-button/` | button input, debounce, short/long press, an LED-mode state machine | katas 06, 07 |
| 03 | `03-uart-rx/` | UART receive interrupt into a ring buffer, a line editor | katas 01, 12 |
| 04 | `04-isr-shared/` | a critical section with PRIMASK, a 64-bit timer from a 16-bit one | kata 12 |
| 05 | `05-hardfault/` | a HardFault handler that tells you what crashed and where; gdb watchpoints on the real chip | kata 13 |
| 06 | `06-memory/` | memory map, stack painting and high-water mark on the real stack | kata 14 |
| 07 | `07-adc-dma/` | ADC3 calibration, timer-triggered scans, circular DMA with half/full interrupts, D-cache invalidate, VDDA and °C from factory calibration | katas 01, 10, 12 |
| 08 | `08-i2c/` | an I²C master driver for I2C4 (the on-board audio codec): TIMINGR, read with repeated start, NACK and timeout handling, scan, stuck-bus recovery | katas 05, 06 |
| 09 | `09-flash-watchdog/` | internal flash driver (erase, 32-byte flash words) under kata 16's settings store, reset cause from `RCC->RSR`, the IWDG | katas 14, 15, 16 |
| 10 | `10-pwm-capture/` | PSC/ARR for a frequency, PWM on TIM1 (MOE), PWM input capture on TIM2 with counter wraps and a "no signal" timeout. One jumper wire, D5 to D3 | katas 05, 06, 10; project 04 |
| 11 | `11-bootloader/` | a bootloader: check an A/B slot image (kata 08's header and CRC), then jump: SysTick and NVIC off, VTOR, MSP, Thumb-bit branch | katas 08, 14; projects 05, 06 |

Only project 10 needs wiring (one jumper). Projects 09 and 11 both use flash sector 6: 09 erases it for its driver checks, which breaks 11's slot B image until you run `make flash` in 11 again.

Each project works like a kata: a header and README explain the idea, `exercise.c` has the `TODO`s, `solution.c` is the model answer. The given `main.c` runs **self-checks on the board** and prints `PASS`/`FAIL` lines over the serial port, then runs a small demo.

01, 03, 05, 07 and 08 also have a lesson page in [`../visual/`](../visual/README.md), with the hints. Its program is `example.c`. It uses ST's register names, but runs on the laptop against a pretend chip (`example.h`), so you don't need the board for it: `make example` in the project's folder.

See the suggested path in [`../README.md`](../README.md) for when to do each one.

Everything was compiled here with `arm-none-eabi-gcc` 13.2 and no warnings, but **none of it has run on a board yet**. If a check fails with the model solution (`make flash-solution`), the bug is probably mine: paste the output.

## One-time setup (laptop)

**1. Install the tools.** This gives you the ARM cross compiler, OpenOCD (talks to the ST-LINK), gdb for ARM, and a serial terminal (laptop):

```bash
sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi openocd gdb-multiarch picocom
```

**2. Allow yourself to use the serial port.** Serial ports belong to the `dialout` group (laptop):

```bash
sudo usermod -aG dialout $USER
```

Then log out and back in (or reboot) so it takes effect. OpenOCD's package already allows the logged-in user to use the ST-LINK.

**3. Fetch ST's register definitions** (laptop). These are the CMSIS headers that give names to every register, like `GPIOC->MODER`. About 50 MB, into `practice/stm32/vendor/` (not committed to git):

```bash
cd ~/microzed-linux/practice/stm32 && make vendor
```

**4. Connect the board.** Plug the USB cable into the board's **ST-LINK** USB connector (UM2679, the board's user manual, shows where it is). Check that the serial port appeared (laptop):

```bash
ls /dev/ttyACM*
```

You should see `/dev/ttyACM0`. If you unplug and replug, it may come back as `ttyACM1`.

## Working on a project

Use two terminals.

**Terminal 1: the serial port.** Leave it open the whole time (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

To quit picocom: Ctrl+A, then Ctrl+X.

**Terminal 2: build and flash**, in the project folder (laptop):

```bash
cd ~/microzed-linux/practice/stm32/01-blinky && make flash
```

`make flash` builds your `exercise.c`, writes it to the chip's flash, and resets the board. The self-check results appear in terminal 1. Press the board's black **RESET** button to run them again.

The other targets, in each project folder:
- `make`: build only. It ends with the FLASH and DTCM usage, and `size` output (kata 14).
- `make flash-solution`: try the model solution. Useful to see what "working" looks like.
- `make diff`: your code next to the model solution.
- `make openocd`, then in another terminal `make gdb`: debug (project 05 shows how).

To restore a starter file and do a project again:

```bash
git restore --source=main exercise.c
```

## Two rules that keep the board safe

1. **Don't change the power supply configuration** (`PWR->CR3`, or `HAL_PWREx_ConfigSupply()` if you use ST's HAL later). On the STM32H7 it can be written only once after power-on, and a value that doesn't match the board's wiring locks the chip. All projects here run at 64 MHz on the default configuration and never touch it. ST's own examples for this board don't either.
2. **If the board stops accepting `make flash`** (for example after a program that turns off the debug pins, or one stuck in a reset loop), it isn't broken. Install STM32CubeProgrammer from st.com, choose "ST-LINK", set Mode = **"Under reset"**, click Connect, then "Full chip erase". The chip is then empty and accepts `make flash` again.

## How the build works

`common/` holds what every project shares:
- `startup.c`: the vector table and `Reset_Handler` (copies `.data`, zeroes `.bss`, calls `main`), in C. This is kata 14's `c_startup()` for real.
- `system.c`: `SystemInit()`: FPU on, clocks back to 64 MHz from the internal HSI oscillator. The comment explains why the debugger makes that necessary.
- `stm32h735.ld`: the linker script, kata 14's memory picture for this chip: code in flash, data and an 8 KB stack in the 128 KB DTCM RAM.
- `board.h` and `leds.c`, `tick.c`, `button.c`, `uart.c`: the board's LEDs, button, millisecond tick and serial port. Projects 01 and 02 write their own versions first.
- `hwcheck.h`: the `PASS`/`FAIL` lines; `cycles.h`: the CPU cycle counter.
- `stm32.mk`: the build rules every project's Makefile includes.

There's no ST HAL here, only registers, so you see what the HAL does for you. ST's STM32CubeIDE, with CubeMX and the HAL, is worth learning after this track. It's what most STM32 jobs use, and these projects make its generated code readable.

## References
- RM0468, STM32H723/733, H725/735, H730 reference manual (st.com): every register.
- PM0253, Cortex-M7 programming manual (st.com): SysTick, NVIC, fault registers.
- UM2679, STM32H735G-DK user manual (st.com): connectors, LEDs, solder bridges.
- ST's board support package: [stm32h735g-dk-bsp](https://github.com/STMicroelectronics/stm32h735g-dk-bsp) (`stm32h735g_discovery.h` has the pins used here).
