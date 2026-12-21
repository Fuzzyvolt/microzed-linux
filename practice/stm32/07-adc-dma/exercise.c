/*
 * Project 07 - ADC3 + timer trigger + DMA double buffer + the D-cache.
 * Your code goes here. Read adc_dma.h and README.md first.
 *
 * Stuck? Hints for each part: practice/visual/adc-dma.html, "Your turn".
 */
#include "adc_dma.h"

/* ---------------- part 1: power-up and calibration ---------------- */

bool adc3_calibrate_enable(void)
{
    /* TODO: the five steps of part 1 in adc_dma.h. False if a wait times out.
     *       Why must every write to CR be a whole value, not |=? */
    return false;
}

/* ---------------- part 2: the DMA ---------------- */

/* TODO: part 4: this buffer lands in DTCM, where DMA1 can't reach it.
 *       Where must it live, and on what boundary must it start? */
uint16_t g_adc_buf[ADC_BUF_LEN];
volatile uint32_t g_dma_errors;
halves_t g_halves;

void dma_start(void)
{
    /* TODO: part 2 of adc_dma.h. From here on every conversion lands in
     *       g_adc_buf, forever, with an interrupt at each half. */
}

void DMA1_Stream0_IRQHandler(void)
{
    /* TODO: handle error, half and complete. If both HT and TC are set,
     *       which happened first? */
}

/* ---------------- part 3: the two halves ---------------- */

void halves_init(halves_t *h)
{
    /* TODO: a fresh start. */
    (void)h;
}

void halves_on_irq(halves_t *h, uint32_t half)
{
    /* TODO: record that a half is full; count an overrun or a wrong order.
     *       What do you write last, and why? */
    (void)h;
    (void)half;
}

int32_t halves_take(halves_t *h)
{
    /* TODO: the newest full half (0 or 1), or -1 if there is nothing new. */
    (void)h;
    return -1;
}

/* ---------------- part 4: reading a half ---------------- */

void half_average(const uint16_t *half, half_avg_t *out)
{
    /* TODO: average each channel, rounded, and find the largest sample.
     *       How are the two channels laid out in the half? */
    (void)half;
    out->vrefint = 0;
    out->temp = 0;
    out->max_raw = 0;
}

void half_read(uint32_t index, half_avg_t *out)
{
    /* TODO: average half "index" as the DMA wrote it, not as the cache
     *       remembers it. */
    half_average(&g_adc_buf[index * HALF_LEN], out);
}

/* ---------------- part 5: the maths ---------------- */

uint32_t vdda_mv(uint32_t vrefint_raw, uint32_t vrefint_cal)
{
    /* TODO: the formula in part 5, rounded. 0 if vrefint_raw is 0. */
    (void)vrefint_raw;
    (void)vrefint_cal;
    return 0;
}

int32_t temp_mdegc(uint32_t ts_raw, uint32_t vdda, uint32_t ts_cal1, uint32_t ts_cal2)
{
    /* TODO: the formula in part 5, rounded half away from zero, with
     *       TEMP_INVALID for a bad calibration. How big does num * 100000 get? */
    (void)ts_raw;
    (void)vdda;
    (void)ts_cal1;
    (void)ts_cal2;
    return 0;
}
