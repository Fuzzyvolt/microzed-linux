# Project 11: a bootloader

A product that can take a firmware update needs two programs. The bootloader never changes. It starts first, checks the app, and only then starts it. If the app is missing or damaged, the bootloader stays in charge instead of jumping into garbage. This is kata 08 (image header, CRC, A/B slots) and kata 14 (what happens before `main`) on the chip.

```
 reset -> 0x08000000 bootloader
            |  check slot A: header, CRC, vectors   (your boot_check_slot)
            |  check slot B: the same
            |  pick the newer valid one
            |  no valid image? stay here, blink red, say why
            v
          stop SysTick, NVIC off, VTOR, MSP, branch   (your boot_jump)
            |
            v
 0x08080400 app's Reset_Handler -> main()   "VTOR = 0x08080400? SysTick runs?"
```

The flash map, the image layout and the jump steps are in `bootloader.h`. Read it first.

## Two programs, two slots
- `boot/`: the bootloader. Linked for flash sector 0 only (`boot/boot.ld`, 128 KB), so it can't grow into slot A. It is `build/exercise.elf`, with your `exercise.c`.
- `app/`: a small app that prints its version, checks what the bootloader left behind, and blinks. It is built twice: once linked for slot A (0x08020400), once for slot B (0x08080400). The only difference is one line in `app/slot_a.ld` and `app/slot_b.ld`.
- `host/`: runs on the laptop. `mkimage` puts kata 08's header in front of the app's `.bin` and pads it to 1 KB, so the vector table lands 1 KB into the slot. `test.c` tests the wrapping and your `boot_check_slot()`.

The image format is kata 08's, unchanged. The Makefile includes kata 08's `fw_image.h` and compiles its `crc32_given.c`, so the laptop and the bootloader use the same code.

The app has its own `SystemInit()` (`app/system_app.c`). The common one ends with `SCB->VTOR = 0x08000000`, which would undo your jump. See Traps.

## What to write
In `exercise.c`:
- Part 1, `boot_check_slot()`: the 8 checks listed in `bootloader.h`. Steps 2 to 7 are kata 08's `fw_check_image()`, adapted to an image in flash. Step 8 checks the two vector words the CPU will load blindly.
- Part 2, `boot_jump()`: the 8 steps listed in `bootloader.h`.

`boot/main.c` (given) calls them, prints what it found, and resets the UART and the LEDs before the jump.

## Run

**1. The laptop tests first.** In this folder (laptop):

```bash
make test
```

It builds Part 1 of your `exercise.c` for the laptop (with `-DHOST_TEST`, which hides Part 2) and runs 45 checks, with AddressSanitizer on. Fix Part 1 until it prints `all good`.

**2. The board.** Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

This builds the bootloader and both apps, wraps the apps with `mkimage`, and writes three things in one OpenOCD run: app 1.0.0 to slot A, app 1.1.0 to slot B, the bootloader to sector 0. With a working `boot_jump()` you should see something like this (your sizes and addresses may differ):

```
######## Project 11 - bootloader
  slot A at 0x08020000: OK, version 1.0.0, 4184 bytes
  slot B at 0x08080000: OK, version 1.1.0, 4184 bytes
Booting slot B, version 1.1.0
  vector table 0x08080400: SP 0x20020000, reset 0x08080AE1

######## Project 11 - app 1.1.0, running from slot B
At main(): VTOR 0x08080400, MSP 0x2001FFF8, PRIMASK 0, SysTick CTRL 0x00000000

== what the bootloader left behind
  PASS  the linker put the vector table at slot + 0x400
  PASS  VTOR = this app's vector table
  ...
```

The green LED blinks fast: that's slot B. Press `r` in picocom to reset into the bootloader again.

**3. A corrupted image.** Still in this folder (laptop):

```bash
make flash-bad
```

This writes app 1.2.0 to slot B with one bit flipped after its CRC was computed, as a bad download would. The bootloader must say `slot B ... payload CRC wrong (corrupted image)` and start slot A's 1.0.0 instead (slow blink).

**4. No image at all** (laptop):

```bash
make erase-slots
```

Both slots are now erased. The bootloader prints `empty (erased flash)` twice and blinks red. Run `make flash` to put the apps back.

The other targets: `make solution`, `make test-solution` and `make flash-solution` use `solution.c`; `make diff`, `make openocd` and `make gdb` work as in the other projects.

Project 09 erases sector 6, the end of slot B, for its flash checks. If slot B shows `payload CRC wrong` after you've run 09, that's why: run `make flash` here again.

## Debugging the jump
With `make openocd` running in one terminal, run `make gdb` in another. It loads the bootloader's symbols and both apps', so `break main` stops twice: in the bootloader, then in the app. To watch the jump itself:

```
break boot_jump
continue
stepi
info registers msp pc
x/x 0xE000ED08
```

`0xE000ED08` is VTOR. After the last `stepi` in `boot_jump`, `pc` should be the app's `Reset_Handler`.

## Traps
- **Forgetting VTOR.** The app's interrupts then run the bootloader's handlers, which write into the bootloader's variables in the app's RAM. The app's SysTick check fails.
- **The app's own SystemInit setting VTOR back.** `common/system.c` and ST's generated `SystemInit()` both write VTOR. In an app behind a bootloader, that points the interrupts back at the bootloader. That's why the app has `app/system_app.c`.
- **Not loading MSP.** The app runs on the bootloader's stack. It often works, until the app's stack meets something. The bootloader's stack is in the lower 64 KB of DTCM here, so the check sees it.
- **Leaving SysTick running.** It fires into the app before the app has set anything up. Turning it off isn't enough if a tick is already pending: clear `PENDSTSET` with `PENDSTCLR`.
- **Branching to the wrong address.** The reset handler is the *content* of word 1, not `vectors + 4`. It already has bit 0 set (Thumb). Clear bit 0, or call an even address, and you get an INVSTATE UsageFault (project 05).
- **`__set_MSP()`, then reading a local.** The compiler may keep locals on the old stack. Read both vector words first, and make the MSP change the very last thing before the branch.
- **Interrupts left off.** `__disable_irq()` with no `__enable_irq()` hands the app PRIMASK = 1. Nothing in the app's startup turns it back on, so no interrupt ever fires.
- **Trusting `payload_len` before checking it fits the slot.** The CRC then reads past the end of flash and the bootloader crashes with a BusFault. On the laptop, AddressSanitizer stops the test.
- **An image linked for the other slot.** Its CRCs are fine, but every address in it is wrong. The reset vector check catches it.

## Check yourself
1. Slot B's image is linked at 0x08080400. Why can't you copy it into slot A and run it? Name two ways real systems get around this.
2. Why does the vector table sit 1 KB into the slot, and not right after the 24-byte header?
3. Why does `release_peripherals()` wait for `USART_ISR_TC` before resetting USART3?
4. Kata 08's rollback needs `confirmed` and `boot_attempts` to survive a reset. Sector 7 is free. Flash erases 128 KB at a time and writes 32 bytes at a time. How would you store them there?
5. Power fails while `make flash-bad` is writing slot B. What does the next boot do? What if there were only one slot?
6. A CRC catches a damaged image, not a malicious one. Where in `boot_check_slot()` would a signature check go? Where does the public key live?

## Next steps
- **MCUboot**: the open-source bootloader used by Zephyr, Apache Mynewt and TF-M. Same ideas, done properly: a header in front of each image, signatures, slot swapping with a scratch area, and a "confirm" step with rollback (kata 08). Read its design document at docs.mcuboot.com.
- **The H7's built-in ROM bootloader**: ST puts a bootloader in the chip's system memory. Start the chip with the BOOT0 pin high and it runs instead of your flash, and it can load firmware over UART, USB and other interfaces. STM32CubeProgrammer talks to it. AN2606 lists the pins for each chip.
- **An updater**: receiving an image over the UART (XMODEM, for example) and writing it into the inactive slot. That needs the flash controller's erase and program sequence (RM0468, "Embedded flash memory"). Not in this project.

## References
- `bootloader.h`, and kata 08's `fw_image.h` for the header.
- PM0253 (Cortex-M7 programming manual): "Vector table offset register", "SysTick", "Nested vectored interrupt controller", "Interrupt control and state register".
- RM0468: "Embedded flash memory" (8 sectors of 128 KB, 256-bit flash words) and "Memory map".
- ST's STM32CubeH7, `Projects/STM32H735G-DK/Applications/ExtMem_CodeExecution/ExtMem_Boot`: ST's own bootloader for this board. Compare its jump with yours.
- AN2606, "STM32 microcontroller system memory boot mode" (st.com).
- MCUboot design: docs.mcuboot.com/design.html.
