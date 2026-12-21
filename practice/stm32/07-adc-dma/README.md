# Project 07: ADC with DMA, a double buffer, and the D-cache

**Start here:** [`visual/adc-dma.html`](../../visual/adc-dma.html). One page with the picture, an example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

A timer starts the ADC 1000 times a second. The DMA copies each result into RAM, round and round, with no CPU work per sample. Two interrupts per round tell the main loop which half of the buffer is ready. The inputs are inside the chip, so no wiring: the temperature sensor and the internal reference VREFINT. From them you get the chip temperature and the supply voltage, using ST's factory calibration values.

```
 TIM6 1 kHz --TRGO--> ADC3 scan: VREFINT (ch 18), temp (ch 17)
                          │ DMA request after each conversion
                          v
 DMA1 stream 0 ──> g_adc_buf in AXI SRAM, circular
                   [ v t v t ... v t | v t v t ... v t ]
                         half 0      ^HT    half 1     ^TC, then back to the start
                          │
 main loop: halves_take() -> invalidate the cache lines -> average -> mV and °C
```

This is kata 01's ring buffer again, with two slots and the DMA as the writer. Kata 10's fixed-point maths turns the raw counts into millivolts and milli-degrees.

## The cache

The Cortex-M7 has a 32 KB data cache. `main.c` turns it on (`SCB_EnableDCache()`; `common/system.c` leaves it off). The CPU then reads RAM through the cache, in 32-byte lines. The DMA writes the RAM directly, and the cache doesn't know.

```
 CPU ── D-cache [old samples] ── AXI SRAM [new samples] <── DMA
```

So before you read a half, throw its cache lines away with `SCB_InvalidateDCache_by_Addr()`. The next read misses the cache and fetches the new data from RAM. `main.c` first shows the effect with a one-line DMA copy, so you see it on your chip before you write any code for it.

Two more rules follow:
- **The buffer must be somewhere the DMA can reach.** The common linker script puts every variable in DTCM, and DMA1 can't reach DTCM. This project's `adc_dma.ld` adds a section `.dma_buffer` in AXI SRAM (0x24000000).
- **The buffer must own its cache lines.** Invalidate works on whole 32-byte lines. If another variable shared a line with the buffer, the invalidate would throw away that variable's newest value too. So: aligned to 32 bytes, halves that are multiples of 32 bytes.

## What to write

In `exercise.c`, five parts. The rules and register names are in `adc_dma.h`.
1. `adc3_calibrate_enable`: wake the ADC up, calibrate it, enable it. The order matters.
2. `dma_start` and `DMA1_Stream0_IRQHandler`: the stream, the DMAMUX request, circular mode, the half and full interrupts.
3. `halves_init`, `halves_on_irq`, `halves_take`: which half is ready, and did the main loop miss one.
4. The `g_adc_buf` placement, `half_average`, `half_read` (with the invalidate).
5. `vdda_mv`, `temp_mdegc`: the maths.

`adc_hw.c` is given: clocks, TIM6, the ADC scan settings, the factory values, the cache demo. Read it.

Stuck? The page has a hint for each part, then the steps: "Your turn", then "Write it".

`make example` runs the page's example on the laptop: a sound level meter with a pretend chip (`example.h`). It ran there, and `example.c` also compiles against ST's headers, but it has not run on a board. Neither has this project.

## Run

Terminal 1 (laptop):

```bash
picocom -b 115200 /dev/ttyACM0
```

Terminal 2 (laptop), in this folder:

```bash
make flash
```

The checks take about 3 seconds. Then the board prints VDDA and the chip temperature every second. Put a finger on the chip and watch the temperature rise. Press `n` to read without the invalidate: the `stale` count goes up and the numbers become nonsense. Press `i` to put the invalidate back.

**Why the nonsense?** After reading each half, `main.c` fills it with `0xFFFF` (in the cache and in RAM). The DMA overwrites the RAM; only the cache keeps the marks. Without the marks, a forgotten invalidate gives you old but plausible numbers, which is worse: the temperature just stops changing.

To see where the buffer landed, in this folder (laptop):

```bash
arm-none-eabi-nm -n build/exercise.elf | grep -E "g_adc_buf|dma_buffer"
```

## Traps
- **Calibrating with the ADC enabled, or skipping the regulator wait.** ADCAL then never clears, or the offset is wrong. Deep power-down off, regulator on, wait, calibrate, wait 4 ADC clocks, enable.
- **`ADC3->CR |= ...`** CR's ADEN, ADCAL, ADSTART are "write 1 to start" bits. A read-modify-write can write back a 1 that starts something again. Write the whole register.
- **No ADC clock.** The reset clock choice is PLL2, which is off here: calibration waits forever. `hw_init()` picks the bus clock / 4 instead.
- **`DMACFG = 0`** (one-shot): the ADC stops sending DMA requests after the first round. The next conversion overruns (OVR).
- **`ADC3->CFGR = DMAEN | DMACFG`** instead of `|=`: it wipes the trigger setup, and nothing converts.
- **`NDTR` in bytes.** It counts transfers: 64 samples, not 128 bytes.
- **The buffer in DTCM** (the default): the DMA gets a bus error, TEIF0, and stops.
- **Invalidate size in samples** (`HALF_LEN`, 32) instead of bytes (`HALF_BYTES`, 64): only the first line is fresh.
- **Not clearing a flag in the interrupt**: the interrupt runs again at once, forever, and the main loop never runs.
- **32-bit maths in `temp_mdegc`**: `num * 100000` is over 2^31 for normal readings.

## Check yourself
1. `g_adc_buf` isn't `volatile`, yet the DMA changes it. Why does the compiler still read it fresh after `SCB_InvalidateDCache_by_Addr()`? (Hint: look at `__DSB()` in `cmsis_gcc.h`.)
2. The DMA sends data *out* of a buffer the CPU filled (a UART transmit, say). What cache operation does that need, and when? Find the one place `adc_hw.c` does it.
3. Your buffer is the first thing in `.dma_buffer`, so it starts at 0x24000000 even without `aligned(32)`. Why is that luck, not design?
4. The other cure is an MPU region that makes the buffer non-cacheable. What do you gain, and what does every read cost?
5. The main loop has 16 ms to read each half. How would you make it longer without making the buffer bigger? And what does a bigger buffer cost in latency?
6. Why does `halves_take` return the newest half when two are ready, and not the oldest?
7. VDDA comes out at 3.25 V. Is the temperature still right? Which line of the maths handles it?
8. Add a third channel on an Arduino header pin A0..A5. UM2679 says which chip pin each one is; the datasheet's pin table says whether that pin is an ADC3 input, and which channel. What changes in `adc_hw.c` (GPIO in analog mode, SQR1, SMPR), the buffer size, and `half_average`?

## References
- RM0468: "Analog-to-digital converters (ADC3)" (on-off control, calibration, DMA one-shot and circular modes, CFGR, SQR1, SMPR2), "DMA controller (DMA)", "DMA request multiplexer (DMAMUX)", "Basic timers (TIM6/TIM7)" (TRGO), and the bus matrix figure (who can reach which RAM).
- DS13313, the STM32H735 datasheet: "Temperature sensor calibration values" and "Internal reference voltage calibration values".
- PM0253: "Cache maintenance operations" (DCIMVAC, DCCMVAC).
- ST's AN4839, "Level 1 cache on STM32F7 Series and STM32H7 Series": the same cache rules, with pictures.
- Kata 01 (ring buffer), kata 10 (fixed point), kata 12 (data shared with an interrupt).
