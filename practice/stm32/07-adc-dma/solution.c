/*
 * Project 07 - model solution. Compare with your exercise.c after you finish.
 */
#include "adc_dma.h"

/* ---------------- part 1: power-up and calibration ---------------- */

bool adc3_calibrate_enable(void)
{
    ADC3->CR = 0;                                   /* DEEPPWD = 0 */
    ADC3->CR = ADC_CR_ADVREGEN;
    cycles_wait(ADC_REGULATOR_WAIT_US * (SYSCLK_HZ / 1000000u));

    ADC3->CR = ADC_CR_ADVREGEN | ADC_CR_ADCAL;      /* ADCALDIF = 0: single-ended */
    if (!wait_reg(&ADC3->CR, ADC_CR_ADCAL, 0u, ADC_CAL_TIMEOUT_US)) {
        return false;
    }
    cycles_wait(ADC_CAL_TO_ENABLE_CYCLES);

    ADC3->ISR = ADC_ISR_ADRDY;
    ADC3->CR = ADC_CR_ADVREGEN | ADC_CR_ADEN;
    return wait_reg(&ADC3->ISR, ADC_ISR_ADRDY, ADC_ISR_ADRDY, ADC_READY_TIMEOUT_US);
}

/* ---------------- part 2: the DMA ---------------- */

uint16_t g_adc_buf[ADC_BUF_LEN] __attribute__((section(".dma_buffer"), aligned(CACHE_LINE)));
volatile uint32_t g_dma_errors;
halves_t g_halves;

void dma_start(void)
{
    DMA_Stream_TypeDef *stream = DMA1_Stream0;

    halves_init(&g_halves);
    g_dma_errors = 0;

    stream->CR = 0;
    while ((stream->CR & DMA_SxCR_EN) != 0u) {
    }
    DMA1->LIFCR = DMA_LIFCR_CFEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CTEIF0
                  | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTCIF0;

    stream->PAR = (uint32_t)(uintptr_t)&ADC3->DR;
    stream->M0AR = (uint32_t)(uintptr_t)g_adc_buf;
    stream->NDTR = ADC_BUF_LEN;
    stream->FCR = 0;                                /* direct mode: no FIFO */
    DMAMUX1_Channel0->CCR = DMAMUX_REQ_ADC3;

    stream->CR = DMA_SxCR_PSIZE_0 | DMA_SxCR_MSIZE_0 | DMA_SxCR_MINC | DMA_SxCR_CIRC
                 | DMA_SxCR_HTIE | DMA_SxCR_TCIE | DMA_SxCR_TEIE;
    stream->CR |= DMA_SxCR_EN;

    ADC3->CFGR |= ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG;
    NVIC_EnableIRQ(DMA1_Stream0_IRQn);
}

void DMA1_Stream0_IRQHandler(void)
{
    uint32_t flags = DMA1->LISR;

    if ((flags & DMA_LISR_TEIF0) != 0u) {
        DMA1->LIFCR = DMA_LIFCR_CTEIF0;
        g_dma_errors = g_dma_errors + 1u;
    }
    if ((flags & DMA_LISR_HTIF0) != 0u) {
        DMA1->LIFCR = DMA_LIFCR_CHTIF0;
        halves_on_irq(&g_halves, 0u);
    }
    if ((flags & DMA_LISR_TCIF0) != 0u) {
        DMA1->LIFCR = DMA_LIFCR_CTCIF0;
        halves_on_irq(&g_halves, 1u);
    }
}

/* ---------------- part 3: the two halves ---------------- */

void halves_init(halves_t *h)
{
    h->done = 0;
    h->taken = 0;
    h->overruns = 0;
    h->out_of_order = 0;
}

void halves_on_irq(halves_t *h, uint32_t half)
{
    uint32_t done = h->done;

    if (done != h->taken) {
        h->overruns = h->overruns + 1u;
    }
    if (half != (done & 1u)) {
        h->out_of_order = h->out_of_order + 1u;
    }
    h->done = done + 1u;
}

int32_t halves_take(halves_t *h)
{
    uint32_t done = h->done;

    if (done == h->taken) {
        return -1;
    }
    h->taken = done;
    return (int32_t)((done - 1u) & 1u);
}

/* ---------------- part 4: reading a half ---------------- */

void half_average(const uint16_t *half, half_avg_t *out)
{
    uint32_t sum_vrefint = 0;
    uint32_t sum_temp = 0;
    uint32_t max_raw = 0;
    uint32_t i;

    for (i = 0; i < HALF_LEN; i++) {
        uint32_t sample = half[i];

        if ((i % ADC_CHANNELS) == SLOT_VREFINT) {
            sum_vrefint += sample;
        } else {
            sum_temp += sample;
        }
        if (sample > max_raw) {
            max_raw = sample;
        }
    }
    out->vrefint = (sum_vrefint + SCANS_PER_HALF / 2u) / SCANS_PER_HALF;
    out->temp = (sum_temp + SCANS_PER_HALF / 2u) / SCANS_PER_HALF;
    out->max_raw = max_raw;
}

void half_read(uint32_t index, half_avg_t *out)
{
    uint16_t *half = &g_adc_buf[index * HALF_LEN];

    SCB_InvalidateDCache_by_Addr(half, (int32_t)HALF_BYTES);
    half_average(half, out);
}

/* ---------------- part 5: the maths ---------------- */

/* num / den rounded half away from zero, den > 0 (kata 10). */
static int64_t div_round_s64(int64_t num, int64_t den)
{
    if (num >= 0) {
        return (num + den / 2) / den;
    }
    return (num - den / 2) / den;
}

uint32_t vdda_mv(uint32_t vrefint_raw, uint32_t vrefint_cal)
{
    if (vrefint_raw == 0u) {
        return 0;
    }
    return (CAL_VDDA_MV * vrefint_cal + vrefint_raw / 2u) / vrefint_raw;
}

int32_t temp_mdegc(uint32_t ts_raw, uint32_t vdda, uint32_t ts_cal1, uint32_t ts_cal2)
{
    int64_t num;
    int64_t den;

    if (ts_cal2 <= ts_cal1) {
        return TEMP_INVALID;
    }
    num = (int64_t)ts_raw * vdda - (int64_t)ts_cal1 * CAL_VDDA_MV;
    den = (int64_t)(ts_cal2 - ts_cal1) * CAL_VDDA_MV;
    return (int32_t)(TS_CAL1_DEGC * 1000
                     + div_round_s64(num * (TS_CAL2_DEGC - TS_CAL1_DEGC) * 1000, den));
}
