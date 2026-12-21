# Project 08: an I²C master driver

**Start here:** [`visual/i2c.html`](../../visual/i2c.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

Most sensors, codecs, EEPROMs and power chips talk I²C: two wires, many devices, each with an address. Here you write the driver for the STM32H7's I2C peripheral, with registers only. The board's I2C4 bus already has an audio codec on it (a WM8994, address 0x1A), so you need no wires. You read its ID register, scan the bus, and make sure that every failure (no answer, no flag, a stuck line) comes back as an error and never as a hang.

```
 PF14 ──SCL──┬───────────┬──────────── CN4 D15 ─┐
 PF15 ──SDA──┼──┬────────┼──┬───────── CN4 D14 ─┤ probe here
 (I2C4)      │  │        │  │                   │
          WM8994 0x1A   touch panel 0x38         GND
          R0 = 0x8994   (or 0x5D/0x14)

 i2c_read_regs(0x1A, 0x0000, 2, buf, 2):
 S 0x34 A 0x00 A 0x00 A Sr 0x35 A 0x89 A 0x94 NA P   -> buf = 89 94
   addr+W   register      addr+R   data
```

## I²C from the bottom

**Open-drain and pull-ups.** Nobody drives a line high. A device either pulls the line low or lets go, and a resistor pulls it high. So two devices can never fight: if one pulls low, the line is low. That's a "wired AND", and the rest of I²C is built on it. The cost is speed: a resistor charging the wire's capacitance gives a slow, rounded rising edge, while the falling edge is sharp.

```
 3V3 ─[R]─┬──────── SDA            the line is low if ANY device pulls it low
          │   │   │
         MCU dev1 dev2             each output: "pull low" or "let go" (open-drain)
```

**SCL and SDA.** The master drives the clock, SCL. Data on SDA may change only while SCL is low, and must be stable while SCL is high. Bits go MSB first.

**START and STOP** are the two exceptions, so they can't be mistaken for data:
- START (S): SDA falls while SCL is high. "Everybody listen."
- STOP (P): SDA rises while SCL is high. "The bus is free."

```
 SCL ‾‾‾‾‾‾\__/‾‾\__/‾‾\__ ... __/‾‾‾‾‾‾‾‾
 SDA ‾‾‾\____X====X====X== ... ____/‾‾‾‾‾
        S    bit7 bit6              P
```

**Address and R/W.** After START, the master sends 8 bits: the 7-bit address, then R/W (0 = write, 1 = read). For the codec, `0x1A << 1 | 0 = 0x34` (write) and `0x35` (read). Datasheets and ST's BSP often give this 8-bit form (`AUDIO_I2C_ADDRESS 0x34`). Know which one you have.

**ACK and NACK.** After every byte the sender lets go of SDA for a 9th clock. The receiver pulls it low (ACK: "got it") or leaves it high (NACK). An address nobody owns gets a NACK, because nobody pulls SDA low. That's how a scan works. When the master reads, it ACKs every byte but the last one. Its NACK says "no more", and then it sends STOP.

**Repeated start (Sr).** To read register 0x0000, the master first *writes* the register number, then *reads*. Between the two it sends a new START without a STOP. The bus stays owned, so no other master can get in between, and the device keeps its register pointer.

**Clock stretching.** A slow device may hold SCL low after a byte, to say "wait". The master sees that SCL didn't rise, and waits. The STM32 does this in hardware. A device that never lets go would make the master wait forever: one reason every wait in your driver needs a timeout.

**Reserved addresses.** 0x00–0x07 and 0x78–0x7F have special meanings (general call, 10-bit addresses and more). A scan skips them.

## SPI, for contrast

SPI uses four push-pull wires: SCLK, MOSI (master out), MISO (master in) and one chip select (CS, active low) *per device*. There are no addresses: CS picks the device. There is no ACK either: the master can't tell whether anybody is listening, so you can't scan an SPI bus. It's full duplex (one byte out and one byte in on every 8 clocks) and much faster (tens of MHz, against I²C's 100 or 400 kHz), because push-pull edges are sharp.

The "mode" says when data is sampled:

| Mode | CPOL (idle clock) | CPHA (sample on) |
|---|---|---|
| 0 | low | first edge (rising) |
| 1 | low | second edge (falling) |
| 2 | high | first edge (falling) |
| 3 | high | second edge (rising) |

A wrong mode often still "works" but with every byte shifted by one bit. Check the device's timing diagram.

## The STM32H7's I2C

This is ST's newer I2C peripheral (F0/F3/F7/L4/G4/H7), not the old F1/F4 one. You don't drive START, address and STOP one by one. You describe the whole transfer in **one write to CR2**, and the hardware runs it:

```c
I2C4->CR2 = (addr7 << 1)                    /* SADD */
          | I2C_CR2_RD_WRN                  /* read; leave out for write */
          | (n << I2C_CR2_NBYTES_Pos)       /* n bytes */
          | I2C_CR2_AUTOEND                 /* STOP after them (else: TC, and wait) */
          | I2C_CR2_START;                  /* go */
```

Then you feed TXDR on each `TXIS`, empty RXDR on each `RXNE`, and wait for `STOPF` (or `TC`, when you want a repeated start next). `NACKF`, `BERR` and `ARLO` report errors. You clear flags by writing to `ICR`, never to `ISR`. Everything is in `i2c.h`.

**TIMINGR** sets the bit timing in "prescaled ticks". With a 250 ns tick, RM0468's example values for 100 kHz are: 5.0 µs low, 4.0 µs high, 500 ns data hold, 1.25 µs data setup. Your `i2c_timingr_100k()` picks the prescaler that gives that tick. The real period is a bit longer than 9 µs: the hardware waits until it *sees* SCL high, so the rise time counts too. Expect 95–102 kHz on the scope. ST's BSP computes TIMINGR with a long search over the spec limits (`I2C_GetTiming()` in `stm32h735g_discovery_bus.c`) and gets different but equally valid numbers. CubeMX does the same.

**The kernel clock.** I2C4 counts with its own "kernel clock", chosen in `RCC->D3CCIPR` I2C4SEL: 00 = PCLK4 (the reset value), 01 = PLL3, 10 = HSI, 11 = CSI. Here PCLK4 is 64 MHz (see `common/system.c`). Your `i2c_init()` sets 00 anyway, in case an earlier program changed it.

## What to write
In `exercise.c`:
- **Part 1, no hardware**: `i2c_timingr_100k`, `i2c_error_from_isr`, `i2c_addr_reserved`. `main.c` tests them first, and they would compile and test on the laptop as they are.
- **Part 2, the driver**: `i2c_init`, the helpers `wait_flag`, `begin`, `finish`, then `i2c_probe`, `i2c_write_reg`, `i2c_read_regs` (with the repeated start), `i2c_scan`, `i2c_bus_recover`.

`i2c_probe` already has its outline. Fill the helpers in first; everything else uses them. The rules for errors and cleanup are in `i2c.h`.

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

The checks take under a second. Then there's a menu for the scope: `i` reads the ID once, `n` probes an empty address, `s` scans again, `l` reads the ID every 10 ms until you press `l` again.

How the error checks make errors on purpose, with no wires:
- **NACK**: an address the scan found empty.
- **Timeout**: `main.c` switches the I2C off (`PE = 0`) behind the driver's back. `TXIS` can then never come.
- **Stuck SDA**: `main.c` bit-bangs the start of a read on the pins, then stops clocking after one bit of the codec's answer. The codec is now driving a 0 and waits for a clock that never comes. That's what an MCU reset in the middle of a read does. Your `i2c_bus_recover` must clock it free.

This was compiled with `arm-none-eabi-gcc` and no warnings, and the model solution passed its checks against a simulated I2C peripheral on the laptop, but **it has not run on a board yet**. If a check fails with `make flash-solution`, the bug is probably mine: paste the output.

The lesson's `example.c` runs on the laptop only (`make example`), with the pretend I2C in `example.h`. It was run here on Linux with gcc, and its register code also compiles against ST's header without warnings.

## Scope it

Probe the Arduino header, CN4: **D15 is SCL** (PF14) and **D14 is SDA** (PF15). The ground clip goes on a GND pin; CN4 has one next to AREF. The codec and touch controller are on the same two wires, so you see all their traffic there.

**Scope** (two channels, 10x probes):
- Trigger: SDA, falling edge, single shot. Press `i` in picocom.
- 100 µs/div shows the whole read, about 0.55 ms: 54 clocks in two bursts, with the repeated start between them.
- 2 µs/div on one bit: SCL low 5 µs, high about 4 µs. The rising edges are slow curves (the pull-up charging the wire), the falling ones sharp. Measure the rise time from 30 % to 70 %: the spec allows up to 1000 ns at 100 kHz. It's about 0.85 × R × C, so it tells you how strong the pull-ups are.
- SDA changes about 500 ns after SCL falls (SDADEL), never while SCL is high, except at S, Sr and P.
- A NACK (press `n`): after the 8 address bits, SDA stays high on the 9th clock, and a STOP follows at once.

**Logic analyser** (for example a cheap 8-channel one with sigrok's PulseView):
- SCL on one channel, SDA on another, ground connected. Sample at 2 MHz or more (at least 10 samples per bit).
- Trigger on SDA falling while SCL is high, or just on SDA falling.
- Add the **I²C decoder** and set SCL and SDA. It shows `Start`, `Address write: 1A`, `ACK`, `Data write: 00`, `Start repeat`, `Address read: 1A`, `Data read: 89`, `Data read: 94`, `NACK`, `Stop`. Some tools show the 8-bit form, `34`/`35`.
- Press `s` to see a scan: 112 short bursts, all NACKed but two or three.

## Traps
- **The 8-bit address**: `SADD` needs `addr7 << 1`. Putting `0x1A` in bits 7..1 as `0x1A` (no shift) addresses 0x0D, and you get a NACK.
- **Writing TIMINGR while PE = 1**: the write is ignored. Disable the peripheral first.
- **Push-pull pins**: the MCU drives SDA high while the codec pulls it low for the ACK. The two outputs short each other, and the read is garbage. Open-drain, always.
- **AUTOEND in the write phase of a read**: the hardware sends a STOP after the register number, and `TC` never comes. Your driver should return `TIMEOUT` here, not hang.
- **Looking at the flag before the errors**: after a NACK the hardware also sends a STOP, so `STOPF` comes too. A probe that only waits for `STOPF` says "found" for every address.
- **Waiting for `TXE` instead of `TXIS`**: `TXE` is also set when nothing is happening (and while PE = 0), so the wait "succeeds" and the byte goes nowhere.
- **Writing `ISR` to clear a flag**: ISR is read-only (except TXE, and TXIS in a mode not used here). Flags are cleared in `ICR`.
- **Not clearing `STOPF`**: the next transfer's `wait_flag(STOPF)` returns at once, before its STOP.
- **Timeouts with interrupts off**: `tick_ms()` needs the SysTick interrupt. In an ISR with a higher priority, or inside `__disable_irq()`, it never moves, and your timeout never comes.
- **Register bytes in the wrong order**: the WM8994 wants the register number MSB first, and sends its values MSB first.

## Check yourself
1. Why open-drain? What would happen if two push-pull outputs drove the same wire to different levels?
2. Reading 2 bytes from the codec took about 550 µs. Count the clocks: where does the time go? How long at 400 kHz?
3. Why does a register read use a repeated start instead of STOP and a new START? What could go wrong on a bus with two masters?
4. Why up to 9 clocks for the bus recovery? Why doesn't resetting the MCU unstick the bus by itself?
5. ST's BSP computes TIMINGR from `HAL_RCC_GetPCLK2Freq()`, but I2C4 runs from PCLK4. When would that give the wrong speed?
6. How would you make the timeouts work with interrupts off? (Hint: `cycles.h`.)
7. An SPI device in mode 3: what is the clock level at idle, and on which edge is data sampled? Why can't you scan an SPI bus the way you scanned I²C?
8. Your driver busy-waits for each byte (about 90 µs at 100 kHz). What would an interrupt-driven or DMA version change, and what would stay the same?

## References
- RM0468, STM32H723/733, H725/735, H730 reference manual (st.com): "Inter-integrated circuit interface (I2C)": the CR2 transfer setup, TIMINGR and its example table, ISR/ICR, software reset. "Reset and clock control (RCC)": D3CCIPR, APB4ENR, APB4RSTR.
- UM10204, the I²C-bus specification (nxp.com): timing limits, reserved addresses, "Bus clear".
- ST's BSP for this board, [stm32h735g-dk-bsp](https://github.com/STMicroelectronics/stm32h735g-dk-bsp): `stm32h735g_discovery_bus.h/.c` (I2C4 pins, AF4, open-drain and pull-up, the timing search), `stm32h735g_discovery_audio.h` (codec address 0x34), `stm32h735g_discovery_ts.h` (touch addresses 0x70, 0xBA, 0x28; 8-bit form).
- ST's component drivers: [stm32-wm8994](https://github.com/STMicroelectronics/stm32-wm8994) (`WM8994_ID` 0x8994, read from register 0), [stm32-ft5336](https://github.com/STMicroelectronics/stm32-ft5336) (chip ID register 0xA8 = 0x51).
- STM32CubeH7, `Projects/STM32H735G-DK/Examples/I2C/I2C_TwoBoards_ComPolling/readme.txt`: SCL PF14 = CN4 D15, SDA PF15 = CN4 D14.
- Linux, `drivers/i2c/i2c-core-base.c` (`i2c_generic_scl_recovery`): the same 9-clock recovery; `drivers/mfd/wm8994-regmap.c`: register defaults (R24 = 0x008B).
