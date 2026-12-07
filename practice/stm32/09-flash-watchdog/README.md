# Project 09: settings in flash, the reset cause, the watchdog

Kata 16 on the real chip, plus the two things every product's boot code does: find out *why* it just reset, and arm a watchdog that resets it if the software hangs. You write the flash driver under kata 16's settings store, the reset-cause decoding, and the watchdog. Each boot adds 1 to a boot counter in flash and stores the reset cause. Then you make the watchdog bite and watch the next boot report it.

```
 boot ──> RCC->RSR ──> reset_cause_decode ──> "independent watchdog"
   │      (flags, then clear them)
   │
   ├──> ss_load / ss_save  (kata 16, unchanged)
   │        │ flash_ops_t
   │        v
   │     flash_erase_sector / flash_program  (you)  ──> FLASH->CR1, SR1, KEYR1
   │        sector 7, 0x080E0000: [rec][rec][rec][rec] ... [FF FF]
   │
   └──> iwdg_start ──> kick every 100 ms ──> stop kicking ──> reset after ~1 s
                                                                   │
            next boot: "reset cause: independent watchdog" <───────┘
```

## Flash on the STM32H735
One bank of 1 MB in 8 sectors of 128 KB. The program uses sectors 0 to 5. `flash_wdg.ld` gives the linker only those 768 KB, so code can never land in the data sectors. Sector 6 is scratch space for the self-checks, and sector 7 holds the settings.

The H7 writes a 256-bit (32-byte) **flash word** at a time and adds ECC bits to it. You write its 8 words, and the controller programs them when the 8th arrives. That's why kata 16 works in 32-byte units and never programs a word twice: the ECC of the second write would be wrong.

While the bank is busy, the CPU can't fetch code from it. Our code runs from that same bank, so the CPU simply stalls until the operation is done: about a second for a sector erase. The SysTick interrupt waits too, so `tick_ms()` falls behind. The self-check times the erase with the cycle counter instead.

## What to write
In `exercise.c`, three parts. The sequences are in `flash_wdg.h`.
1. `reset_cause_decode`: RCC->RSR flags to a cause. No hardware involved, so `make host` checks it on the laptop.
2. `reset_flags_read_and_clear`, then the flash driver: `flash_unlock`, `flash_lock`, `flash_wait`, `flash_erase_sector`, `flash_program`.
3. `iwdg_start` and `iwdg_kick`.

The store is kata 16's model solution, linked straight from `c-katas/16-settings-flash/`. Once your own kata 16 passes, run it on the chip instead (laptop, in this folder):

```bash
make STORE_SRC=../../c-katas/16-settings-flash/exercise.c flash
```

## Run
Part 1 first, on the laptop, in this folder:

```bash
make host
```

Then on the board. Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

Read the boot report, then press RESET a few times: the boot counter goes up, and the cause says "NRST pin". `make flash` doesn't touch sector 7 (OpenOCD erases only the sectors the program needs), so the counter survives a new build too.

**The watchdog test.** Press `w` in picocom, or the USER button. The board stops kicking and prints the milliseconds since the last kick. The last number before the restart is the real timeout (about 1000; the LSI oscillator is not precise). The next boot checks that the cause is the watchdog. Press `r` for a software reset to compare.

## Traps
- **The order of the reset flags.** Almost every reset sets `PINRSTF` too, because internal resets pull the NRST pin low. Test it last, or every watchdog reset looks like a button press. Power-on also sets `BORRSTF`, so test `PORRSTF` first.
- **Not clearing the flags.** They pile up: after a watchdog reset and then a press on RESET, both `IWDG1RSTF` and `PINRSTF` are set, and you report the watchdog again. RM0468 says RMVF is "set and reset by software": set it, then clear it again. The register is reset only by a power-on, so a forgotten RMVF = 1 can hide the flags of the next reset.
- **A wrong unlock key**, or the keys in the wrong order: the controller stays locked until the next reset.
- **`SNB` without the shift**, or not cleared first: you erase the wrong sector. Sector 0 is your program. The guard at the top of `flash_erase_sector` checks the number you pass in, but not what you write into CR1. If the board goes silent after an erase, `make flash` puts the program back.
- **Not waiting for `QW`** before the next flash word or before clearing `PG`: you get `INCERR` or `PGSERR`, and the flash word is lost.
- **Not checking the error flags**, or not clearing them: one old error makes every later operation look failed.
- **`*(uint32_t *)&data[i]` on unaligned data**: a plain `LDR` copes on the M7, but the compiler may merge two into an `LDRD`, which faults (kata 15). Copy the bytes with `memcpy`.
- **Writing `PR` and `RLR` before `0xCCCC`**: the updates need the LSI clock, which starting the watchdog switches on. Without it, `SR` never clears.
- **Starting the watchdog before a long flash job.** A sector erase takes longer than the 1 s timeout, and you can't kick during it: the CPU is stalled. The settings are saved *before* `iwdg_start`. In a real product, save before arming it, or use a longer timeout, or run the erase code from RAM and kick in between.

## Things to know before you ship it
- **ECC on reads.** A flash word torn by a power cut can fail its ECC check. Reading it then raises a bus fault, not just a bad CRC (`DBECCERR` in `FLASH->SR1`, address in `ECC_FA1`). Kata 16's CRC handles the torn record, but not the fault: that needs a BusFault handler that skips the bad slot (project 05).
- **D-cache.** This track runs with the caches off. With the D-cache on, the CPU can read stale data after an erase. Call `SCB_InvalidateDCache_by_Addr()` on the sector after erasing or programming (project 07 shows the D-cache).
- **The debugger.** OpenOCD freezes the IWDG while the CPU is halted (`DBGMCU->APB4FZ1`, set when it connects), so you can sit at a breakpoint. Without that, the watchdog would reset the board under gdb.
- **Wear.** A sector survives 10 000 erases. `main.c` erases sector 6 at every boot for its checks, but skips it after a watchdog or software reset, so a reset loop can't wear it out overnight.
- **Project 11 shares sector 6.** Its slot B (0x08080000–0x080DFFFF) ends in sector 6, so running this project breaks slot B's image. Run `make flash` in `11-bootloader/` again to rewrite it.

## Check yourself
1. Why test `PORRSTF` before `BORRSTF`? What would your device report after every power-on if you swapped them?
2. The store uses one sector here. Draw what happens when the power fails during the erase of the 2049th save. How would you use sectors 6 and 7 as a ping-pong pair instead? What would you give up?
3. Why can't you kick the watchdog during a sector erase? Name two ways to keep a 1 s watchdog and still erase 128 KB.
4. The IWDG runs from the LSI, not the main clock. Why does that matter for a watchdog? What does the *window* watchdog (WWDG) catch that the IWDG doesn't?
5. Your product resets every 30 minutes in the field, and the stored cause says IWDG. What do you add to find out where the code was stuck? (Hint: kata 14's `.noinit`, and project 05.)
6. `g_wdg_test` is in `.noinit`. Why is it still there after the watchdog reset? What does it hold after a power cut?
7. The boot counter is written on every boot. At one reset a minute, how long until sector 7 has been erased 10 000 times?

## References
- RM0468: "Embedded flash memory (FLASH)": flash words, `FLASH_CR`, `FLASH_SR`, `FLASH_CCR`, unlock keys, ECC. "Independent watchdog (IWDG)": the configuration sequence. "Reset and clock control (RCC)": "Reset source identification" and `RCC_RSR`.
- STM32H723/733 and H725/735 datasheets: "Flash memory characteristics" (erase and program times, endurance) and the LSI frequency range.
- ST's HAL source, `stm32h7xx_hal_flash.c` (`HAL_FLASH_Program`, `FLASH_WaitForLastOperation`) and `stm32h7xx_hal_iwdg.c`: the same sequences, with more checks.
- Kata 14 (`.noinit`), kata 15 (function-pointer tables, unaligned access), kata 16 (the store).
