/*
 * Project 07 - ADC3 + timer trigger + DMA double buffer + the D-cache.
 * Your code goes here. Read adc_dma.h and README.md first.
 */
#include "adc_dma.h"

/* ---------------- part 1: power-up and calibration ---------------- */

bool adc3_calibrate_enable(void)
{
    /* TODO, in this order (adc_dma.h, part 1). Write CR whole, no |=:
     *   CR = 0                          leave deep power-down
     *   CR = ADVREGEN; cycles_wait(ADC_REGULATOR_WAIT_US * (SYSCLK_HZ / 1000000u))
     *   CR = ADVREGEN | ADCAL; wait_reg(&ADC3->CR, ADC_CR_ADCAL, 0u, ADC_CAL_TIMEOUT_US)
     *                                   (return false if it times out)
     *   cycles_wait(ADC_CAL_TO_ENABLE_CYCLES)
     *   ISR = ADRDY (clears it); CR = ADVREGEN | ADEN
     *   return wait_reg(&ADC3->ISR, ADC_ISR_ADRDY, ADC_ISR_ADRDY, ADC_READY_TIMEOUT_US)
     */
    return false;
}

/* ---------------- part 2: the DMA ---------------- */

/* TODO (part 4): put this buffer in AXI SRAM, on a cache-line boundary:
 *     __attribute__((section(".dma_buffer"), aligned(CACHE_LINE)))
 * Here, it lands in DTCM with everything else, where DMA1 can't reach it. */
uint16_t g_adc_buf[ADC_BUF_LEN];
volatile uint32_t g_dma_errors;
halves_t g_halves;

void dma_start(void)
{
    /* TODO (adc_dma.h, part 2):
     *   halves_init(&g_halves); g_dma_errors = 0
     *   DMA1_Stream0->CR = 0, then wait until its EN reads 0
     *   DMA1->LIFCR = the five stream 0 flags (CFEIF0 CDMEIF0 CTEIF0 CHTIF0 CTCIF0)
     *   PAR = &ADC3->DR, M0AR = g_adc_buf, NDTR = ADC_BUF_LEN, FCR = 0 (direct mode)
     *   DMAMUX1_Channel0->CCR = DMAMUX_REQ_ADC3
     *   CR = PSIZE_0 | MSIZE_0 | MINC | CIRC | HTIE | TCIE | TEIE; then CR |= EN
     *   ADC3->CFGR |= ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG
     *   NVIC_EnableIRQ(DMA1_Stream0_IRQn)
     */
}

void DMA1_Stream0_IRQHandler(void)
{
    /* TODO: flags = DMA1->LISR, read once. Then, in this order:
     *   TEIF0: clear it (LIFCR = CTEIF0), g_dma_errors++
     *   HTIF0: clear it, halves_on_irq(&g_halves, 0)
     *   TCIF0: clear it, halves_on_irq(&g_halves, 1)
     * A flag you don't clear brings you straight back here, forever.
     */
}

/* ---------------- part 3: the two halves ---------------- */

void halves_init(halves_t *h)
{
    /* TODO: done, taken, overruns, out_of_order = 0 */
    (void)h;
}

void halves_on_irq(halves_t *h, uint32_t half)
{
    /* TODO: read done once.
     *   done != taken        -> overruns++  (the previous half was never taken)
     *   half != (done & 1)   -> out_of_order++
     *   done = done + 1      (last)
     */
    (void)h;
    (void)half;
}

int32_t halves_take(halves_t *h)
{
    /* TODO: done = h->done (once). Equal to taken -> -1.
     *       Else taken = done; return (done - 1) & 1, as int32_t. */
    (void)h;
    return -1;
}

/* ---------------- part 4: reading a half ---------------- */

void half_average(const uint16_t *half, half_avg_t *out)
{
    /* TODO: for each of the HALF_LEN samples: i % ADC_CHANNELS == SLOT_VREFINT
     * goes to the VREFINT sum, the others to the temperature sum; track the
     * largest. Averages: (sum + SCANS_PER_HALF / 2) / SCANS_PER_HALF. */
    (void)half;
    out->vrefint = 0;
    out->temp = 0;
    out->max_raw = 0;
}

void half_read(uint32_t index, half_avg_t *out)
{
    /* TODO: half = &g_adc_buf[index * HALF_LEN];
     *   SCB_InvalidateDCache_by_Addr(half, (int32_t)HALF_BYTES)   bytes, not samples!
     *   half_average(half, out) */
    half_average(&g_adc_buf[index * HALF_LEN], out);
}

/* ---------------- part 5: the maths ---------------- */

uint32_t vdda_mv(uint32_t vrefint_raw, uint32_t vrefint_cal)
{
    /* TODO: CAL_VDDA_MV * vrefint_cal / vrefint_raw, rounded (add raw / 2 first).
     *       vrefint_raw == 0 -> 0. */
    (void)vrefint_raw;
    (void)vrefint_cal;
    return 0;
}

int32_t temp_mdegc(uint32_t ts_raw, uint32_t vdda, uint32_t ts_cal1, uint32_t ts_cal2)
{
    /* TODO (adc_dma.h, part 5), all in int64_t:
     *   ts_cal2 <= ts_cal1 -> TEMP_INVALID
     *   num = ts_raw * vdda - ts_cal1 * CAL_VDDA_MV
     *   den = (ts_cal2 - ts_cal1) * CAL_VDDA_MV
     *   return 30000 + num * 100000 / den, rounded half away from zero
     * A small div_round_s64(num, den) helper, like kata 10's, keeps it clear. */
    (void)ts_raw;
    (void)vdda;
    (void)ts_cal1;
    (void)ts_cal2;
    return 0;
}
