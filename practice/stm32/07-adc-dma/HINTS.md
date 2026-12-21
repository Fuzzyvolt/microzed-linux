# Hints: Project 07: ADC, DMA and the D-cache

Try on your own first, for 15 to 20 minutes. Then read **one** nudge, for the part you are stuck on, and go back to your code. The steps further down are nearly the answer: open them only if the nudge was not enough.

## Nudges

- **`adc3_calibrate_enable`**: The header gives the order. For each step ask: am I waiting for a *time* or for a *flag*? `cycles_wait()` does the first, `wait_reg()` the second.
- **g_adc_buf placement**: A section name and an alignment, both attributes on the variable. The end of part 4 in `adc_dma.h` has the syntax. `HALF_BYTES` and `CACHE_LINE` tell you why the boundary matters.
- **`dma_start`**: Set up from the inside out: the stream switched off and its old flags cleared, then from / to / how many, then who triggers it (DMAMUX), then the mode bits, and EN last. EN does not drop to 0 at once: check it. After that, two things outside the DMA still need switching on.
- **`DMA1_Stream0_IRQHandler`**: Read the flags once into a variable. The flags are read in one register and cleared in another one. What happens if you leave one set?
- **`halves_init`**: Four counters.
- **`halves_on_irq`**: Use the table in part 3: before the event, what do `done` and `taken` say if the main loop kept up? And which half do you expect when `done` is even? Kata 12 answers the "last" question.
- **`halves_take`**: The interrupt can change `done` while you work. How many times should you read it? If `done` is 3, which half just filled?
- **`half_average`**: The samples alternate: v t v t. What tells you which channel sample `i` belongs to? How do you make an integer division round instead of truncate (kata 10)?
- **`half_read`**: One call before the average. Check the unit of its size argument: samples or bytes?
- **`vdda_mv`**: Multiply first, divide last. What do you add before dividing to round?
- **`temp_mdegc`**: Below 30 °C the numerator is negative, so "add half, then divide" rounds the wrong way. Kata 10's `div_round` solved that. In which type must the first multiplication already happen?

## Steps (nearly the answer)

<details>
<summary>adc3_calibrate_enable</summary>

```text
in this order (adc_dma.h, part 1). Write CR whole, no |=:
CR = 0                          leave deep power-down
CR = ADVREGEN; cycles_wait(ADC_REGULATOR_WAIT_US * (SYSCLK_HZ / 1000000u))
CR = ADVREGEN | ADCAL; wait_reg(&ADC3->CR, ADC_CR_ADCAL, 0u, ADC_CAL_TIMEOUT_US)
                                (return false if it times out)
cycles_wait(ADC_CAL_TO_ENABLE_CYCLES)
ISR = ADRDY (clears it); CR = ADVREGEN | ADEN
return wait_reg(&ADC3->ISR, ADC_ISR_ADRDY, ADC_ISR_ADRDY, ADC_READY_TIMEOUT_US)
```

</details>

<details>
<summary>g_adc_buf placement</summary>

```text
put this buffer in AXI SRAM, on a cache-line boundary:
    __attribute__((section(".dma_buffer"), aligned(CACHE_LINE)))
Here, it lands in DTCM with everything else, where DMA1 can't reach it.
```

</details>

<details>
<summary>dma_start</summary>

```text
halves_init(&g_halves); g_dma_errors = 0
DMA1_Stream0->CR = 0, then wait until its EN reads 0
DMA1->LIFCR = the five stream 0 flags (CFEIF0 CDMEIF0 CTEIF0 CHTIF0 CTCIF0)
PAR = &ADC3->DR, M0AR = g_adc_buf, NDTR = ADC_BUF_LEN, FCR = 0 (direct mode)
DMAMUX1_Channel0->CCR = DMAMUX_REQ_ADC3
CR = PSIZE_0 | MSIZE_0 | MINC | CIRC | HTIE | TCIE | TEIE; then CR |= EN
ADC3->CFGR |= ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG
NVIC_EnableIRQ(DMA1_Stream0_IRQn)
```

</details>

<details>
<summary>DMA1_Stream0_IRQHandler</summary>

```text
flags = DMA1->LISR, read once. Then, in this order:
  TEIF0: clear it (LIFCR = CTEIF0), g_dma_errors++
  HTIF0: clear it, halves_on_irq(&g_halves, 0)
  TCIF0: clear it, halves_on_irq(&g_halves, 1)
A flag you don't clear brings you straight back here, forever.
```

</details>

<details>
<summary>halves_init</summary>

```text
done, taken, overruns, out_of_order = 0
```

</details>

<details>
<summary>halves_on_irq</summary>

```text
read done once.
done != taken        -> overruns++  (the previous half was never taken)
half != (done & 1)   -> out_of_order++
done = done + 1      (last)
```

</details>

<details>
<summary>halves_take</summary>

```text
done = h->done (once). Equal to taken -> -1.
Else taken = done; return (done - 1) & 1, as int32_t.
```

</details>

<details>
<summary>half_average</summary>

```text
for each of the HALF_LEN samples: i % ADC_CHANNELS == SLOT_VREFINT
goes to the VREFINT sum, the others to the temperature sum; track the
largest. Averages: (sum + SCANS_PER_HALF / 2) / SCANS_PER_HALF.
```

</details>

<details>
<summary>half_read</summary>

```text
half = &g_adc_buf[index * HALF_LEN];
SCB_InvalidateDCache_by_Addr(half, (int32_t)HALF_BYTES)   bytes, not samples!
half_average(half, out)
```

</details>

<details>
<summary>vdda_mv</summary>

```text
CAL_VDDA_MV * vrefint_cal / vrefint_raw, rounded (add raw / 2 first).
vrefint_raw == 0 -> 0.
```

</details>

<details>
<summary>temp_mdegc</summary>

```text
all in int64_t:
  ts_cal2 <= ts_cal1 -> TEMP_INVALID
  num = ts_raw * vdda - ts_cal1 * CAL_VDDA_MV
  den = (ts_cal2 - ts_cal1) * CAL_VDDA_MV
  return 30000 + num * 100000 / den, rounded half away from zero
A small div_round_s64(num, den) helper, like kata 10's, keeps it clear.
```

</details>
