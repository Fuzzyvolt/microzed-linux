/*
 * adc_dma.h - project 07: a timer starts the ADC, the DMA stores the
 * results, and the CPU reads them through the D-cache.
 * Do not change this file; write exercise.c.
 *
 * TIM6 ticks 1000 times a second. Each tick (its TRGO output) starts one
 * scan of ADC3: two conversions, the internal reference VREFINT and the
 * temperature sensor. No wires needed. DMA1 stream 0 copies each result
 * from ADC3->DR into g_adc_buf, round and round (circular mode):
 *
 *   TIM6 1 kHz --TRGO--> ADC3: VREFINT (ch 18), temp (ch 17) --DR--> DMA1 stream 0
 *                                                                       |
 *   g_adc_buf (AXI SRAM)   half 0                    half 1             v
 *   [ v t v t ... v t | v t v t ... v t ]  <-- written in a circle, 16 scans per half
 *                     ^ HT interrupt      ^ TC interrupt, then back to the start
 *
 * Half transfer (HT): half 0 is full, the DMA is now filling half 1.
 * Transfer complete (TC): half 1 is full, the DMA goes back to half 0.
 * While the DMA fills one half, the main loop reads the other one. This is
 * "double buffering", and it is kata 01's ring buffer with two slots, done
 * by hardware: the DMA is the writer, the main loop the reader.
 *
 * ------------------------------------------------------------------------
 * Part 1: ADC3 power-up and calibration, adc3_calibrate_enable().
 *
 * After reset the ADC is in deep power-down. The order matters (RM0468,
 * "ADC3 on-off control" and "Calibration"):
 *
 *   1. ADC3->CR = 0                       DEEPPWD = 0: leave deep power-down
 *   2. ADC3->CR = ADVREGEN                switch on the ADC's own regulator,
 *      wait ADC_REGULATOR_WAIT_US         then let it settle (tADCVREG_STUP)
 *   3. ADC3->CR = ADVREGEN | ADCAL        calibrate, ADEN = 0, ADCALDIF = 0
 *      wait until ADCAL reads 0           (single-ended inputs: ours are)
 *   4. wait ADC_CAL_TO_ENABLE_CYCLES      ADEN is ignored for 4 ADC clocks
 *                                         after ADCAL clears
 *   5. ADC3->ISR = ADRDY                  clear ADRDY (write 1 to clear)
 *      ADC3->CR = ADVREGEN | ADEN         enable,
 *      wait until ISR has ADRDY           then wait until it is ready
 *
 * CR's ADEN, ADDIS, ADSTART, ADSTP and ADCAL are "set only" bits: writing 1
 * starts an action, writing 0 does nothing. So write the whole register as
 * above, don't use |=: CR |= ADEN while ADCAL still reads 1 would start
 * another calibration.
 * The clock: the ADC needs one before it can calibrate. hw_init() (given)
 * picks the AHB clock / 4 = 16 MHz (CCR CKMODE = 11). ADC1 and ADC2 also
 * have BOOST bits to match their clock; ADC3 on this chip has none.
 *
 * ------------------------------------------------------------------------
 * Part 2: the DMA, dma_start() and DMA1_Stream0_IRQHandler().
 *
 *   DMA1_Stream0->CR    must be 0 (EN = 0) while you set up the stream
 *   DMA1->LIFCR         clear stream 0's old flags: CFEIF0 CDMEIF0 CTEIF0 CHTIF0 CTCIF0
 *   DMA1_Stream0->PAR   from: &ADC3->DR
 *   DMA1_Stream0->M0AR  to:   g_adc_buf
 *   DMA1_Stream0->NDTR  ADC_BUF_LEN transfers (one per sample, NOT bytes)
 *   DMAMUX1_Channel0->CCR = DMAMUX_REQ_ADC3     DMAMUX1 channel n feeds DMA1 stream n:
 *                                               this connects ADC3 to stream 0
 *   DMA1_Stream0->CR    PSIZE = MSIZE = 16 bit (DMA_SxCR_PSIZE_0, DMA_SxCR_MSIZE_0),
 *                       MINC (next sample, next address), CIRC (go round),
 *                       DIR = 00 (peripheral to memory), HTIE, TCIE, TEIE.
 *                       Then, in a second write, EN.
 *   ADC3->CFGR          |= ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG
 *                       DMAEN: send a DMA request after each conversion.
 *                       DMACFG = 1: keep doing it forever (circular). With 0
 *                       ("one shot") the ADC stops after the first round.
 *   NVIC_EnableIRQ(DMA1_Stream0_IRQn)
 *
 * The interrupt: DMA1->LISR has stream 0's flags HTIF0, TCIF0, TEIF0. Clear
 * each one you handle by writing its C...IF0 bit to DMA1->LIFCR. Handle HT
 * before TC: if both are set, HT happened first.
 *
 * ------------------------------------------------------------------------
 * Part 3: which half is ready? halves_on_irq() and halves_take().
 *
 * Plain logic, no registers (main.c tests it before the hardware runs):
 *
 *   done   halves the DMA has filled. Only the interrupt writes it.
 *   taken  value of done when the main loop last took a half. Only the
 *          main loop writes it.
 *
 *   done:      0    1    2    3    4 ...
 *   event:       HT   TC   HT   TC
 *   ready:       h0   h1   h0   h1          the half that just filled is (done - 1) & 1
 *
 * halves_on_irq(h, half), from the interrupt, half = 0 (HT) or 1 (TC):
 *   - if done != taken: the main loop never took the previous half, and the
 *     DMA is about to overwrite it. Count an overrun.
 *   - if half != (done & 1): HT and TC didn't alternate. Count out_of_order.
 *   - done = done + 1   (last: kata 12, publish after the work)
 * halves_take(h), from the main loop:
 *   - read done ONCE. If it equals taken, nothing new: return -1.
 *   - taken = done; return the newest ready half, (done - 1) & 1.
 *     If more than one half completed, the older ones are being
 *     overwritten: the newest is the only safe one.
 * Deadline: after a half is ready, the main loop has one half-period
 * (SCANS_PER_HALF ms = 16 ms) to take and read it.
 *
 * ------------------------------------------------------------------------
 * Part 4: the D-cache, half_read().
 *
 * main.c switches the Cortex-M7's data cache on (SCB_EnableDCache). The
 * CPU then reads AXI SRAM through the cache, in 32-byte lines. The DMA
 * writes the RAM directly and doesn't tell the cache:
 *
 *   CPU --- D-cache [line: old samples] --- AXI SRAM [new samples] <--- DMA
 *
 * If a line of the half is still in the cache from last time, the CPU
 * reads the OLD samples. Before reading a half, throw its cache lines away:
 *
 *   SCB_InvalidateDCache_by_Addr(address, size_in_bytes)
 *
 * The next read then misses the cache and fetches the new data from RAM.
 * Invalidate works on whole 32-byte lines. If the buffer shared a line with
 * another variable, invalidating would throw away that variable's newest
 * value too. So the buffer starts on a 32-byte boundary and its halves are
 * multiples of 32 bytes (checked below).
 *
 * Where the buffer lives: the common linker script puts all variables in
 * DTCM, which DMA1 can't reach (a DMA transfer error). adc_dma.ld (this
 * project) adds a section ".dma_buffer" in AXI SRAM at 0x24000000. Put
 * g_adc_buf there with
 *     __attribute__((section(".dma_buffer"), aligned(CACHE_LINE)))
 * It isn't zeroed at start-up (the DMA fills it).
 *
 * The other cure is to make that RAM non-cacheable with the MPU. Then no
 * invalidate is needed, but every read goes to the slower RAM.
 *
 * ------------------------------------------------------------------------
 * Part 5: the maths, vdda_mv() and temp_mdegc(). Kata 10 on real data.
 *
 * In the factory, ST measured with VDDA = 3.3 V (CAL_VDDA_MV) and stored
 * the raw 12-bit results in system memory (read by factory_cal_read()):
 *   VREFINT_CAL   the internal reference (about 1.21 V), at 30 C
 *   TS_CAL1       the temperature sensor at 30 C  (TS_CAL1_DEGC)
 *   TS_CAL2       the temperature sensor at 130 C (TS_CAL2_DEGC)
 *
 * VDDA (the ADC's full scale; VREF+ = VDDA on this board): VREFINT is a
 * fixed voltage, so if it reads higher than in the factory, VDDA is lower:
 *
 *   vdda_mv = CAL_VDDA_MV * VREFINT_CAL / vrefint_raw          rounded
 *
 * Temperature: first scale the reading to what it would be at 3.3 V, then
 * interpolate on the line through the two factory points:
 *
 *   ts_3v3 = ts_raw * vdda_mv / CAL_VDDA_MV
 *   T      = 30 C + (ts_3v3 - TS_CAL1) * (130 C - 30 C) / (TS_CAL2 - TS_CAL1)
 *
 * In milli-degrees, in integers, with ONE division at the end:
 *
 *   num = ts_raw * vdda_mv - TS_CAL1 * CAL_VDDA_MV
 *   den = (TS_CAL2 - TS_CAL1) * CAL_VDDA_MV
 *   T_mdegc = 30000 + num * 100000 / den       rounded half away from zero
 *
 * num * 100000 is up to about 1.5e12: use int64_t. num is negative below
 * 30 C, so round negative numbers the right way (kata 10's div_round).
 */
#ifndef ADC_DMA_H
#define ADC_DMA_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"
#include "cycles.h"

/* ---- the sampling plan ---- */
#define ADC_RATE_HZ      1000u      /* TIM6 TRGO: one scan per millisecond */
#define ADC_CHANNELS     2u         /* per scan, in this order: */
#define SLOT_VREFINT     0u         /*   rank 1: VREFINT,            ADC3 channel 18 */
#define SLOT_TEMP        1u         /*   rank 2: temperature sensor, ADC3 channel 17 */
#define ADC_CH_VREFINT   18u
#define ADC_CH_TEMP      17u
#define SCANS_PER_HALF   16u        /* a half fills every 16 ms */
#define HALF_LEN         (SCANS_PER_HALF * ADC_CHANNELS)   /* 32 samples in a half */
#define ADC_BUF_LEN      (2u * HALF_LEN)                   /* 64 samples, both halves */
#define HALF_BYTES       (HALF_LEN * 2u)                   /* 64 bytes: 2 cache lines */
#define CACHE_LINE       32u        /* Cortex-M7 D-cache line, bytes */
#define ADC_RAW_MAX      4095u      /* ADC3 is a 12-bit ADC: 0..4095 */

_Static_assert(HALF_BYTES % CACHE_LINE == 0u, "a half must be whole cache lines");

/* RM0468, "DMAMUX1: assignment of multiplexer inputs to resources". */
#define DMAMUX_REQ_ADC3  115u

/* ---- part 1 ---- */
#define ADC_REGULATOR_WAIT_US     20u   /* tADCVREG_STUP is 10 us: wait twice that */
#define ADC_CAL_TIMEOUT_US        10000u
#define ADC_READY_TIMEOUT_US      1000u
#define ADC_CAL_TO_ENABLE_CYCLES  64u   /* CPU cycles: 4 ADC clocks at 16 MHz = 16, with margin */

bool adc3_calibrate_enable(void);       /* steps 1..5 above; false on a timeout */

/* Wait until (*reg & mask) == want, at most timeout_us microseconds.
 * True if it got there in time. Given, for part 1. */
static inline bool wait_reg(volatile uint32_t *reg, uint32_t mask, uint32_t want, uint32_t timeout_us)
{
    uint32_t start = cycles_now();

    while ((*reg & mask) != want) {
        if ((uint32_t)(cycles_now() - start) > timeout_us * (SYSCLK_HZ / 1000000u)) {
            return false;
        }
    }
    return true;
}

/* ---- parts 2 and 4: the buffer, the DMA and its interrupt ---- */
extern uint16_t g_adc_buf[ADC_BUF_LEN];     /* defined in exercise.c, in AXI SRAM */
extern volatile uint32_t g_dma_errors;      /* TEIF0 seen by the interrupt */

void dma_start(void);                       /* call after adc3_configure_scan() */
void DMA1_Stream0_IRQHandler(void);

/* ---- part 3: the two halves ---- */
typedef struct {
    volatile uint32_t done;         /* halves filled (interrupt writes) */
    volatile uint32_t taken;        /* done, when last taken (main loop writes) */
    volatile uint32_t overruns;     /* a half filled before the previous one was taken */
    volatile uint32_t out_of_order; /* HT and TC didn't alternate */
} halves_t;

extern halves_t g_halves;           /* the interrupt's, defined in exercise.c */

void halves_init(halves_t *h);                      /* all four counters 0 */
void halves_on_irq(halves_t *h, uint32_t half);     /* interrupt: half 0 (HT) or 1 (TC) is full */
int32_t halves_take(halves_t *h);                   /* main loop: newest ready half, or -1 */

/* ---- part 4: reading a half ---- */
typedef struct {
    uint32_t vrefint;   /* average of the half's VREFINT samples, rounded */
    uint32_t temp;      /* average of its temperature samples, rounded */
    uint32_t max_raw;   /* largest sample in the half. Above ADC_RAW_MAX means
                         * it isn't an ADC result: stale data (main.c marks
                         * each half with 0xFFFF after you've read it) */
} half_avg_t;

/* Plain logic: average SCANS_PER_HALF scans of [VREFINT, temp], rounded
 * ((sum + n / 2) / n), and find the largest sample. */
void half_average(const uint16_t *half, half_avg_t *out);

/* Invalidate half `index` (0 or 1) in the D-cache, then half_average it. */
void half_read(uint32_t index, half_avg_t *out);

/* ---- part 5: the maths ---- */
#define CAL_VDDA_MV      3300u      /* VDDA during the factory measurements */
#define TS_CAL1_DEGC     30
#define TS_CAL2_DEGC     130
#define TEMP_INVALID     INT32_MIN  /* returned if TS_CAL2 <= TS_CAL1 */

/* CAL_VDDA_MV * vrefint_cal / vrefint_raw, rounded. 0 if vrefint_raw is 0. */
uint32_t vdda_mv(uint32_t vrefint_raw, uint32_t vrefint_cal);

/* Temperature in milli-degrees C (41250 = 41.25 C), formula above. */
int32_t temp_mdegc(uint32_t ts_raw, uint32_t vdda, uint32_t ts_cal1, uint32_t ts_cal2);

/* ---- adc_hw.c, given ---- */
typedef struct {
    uint32_t vrefint;   /* VREFINT_CAL, from 0x1FF1E860 */
    uint32_t ts1;       /* TS_CAL1, from 0x1FF1E820 */
    uint32_t ts2;       /* TS_CAL2, from 0x1FF1E840 */
    bool scaled;        /* true if they looked 16-bit and were scaled to 12 */
} factory_cal_t;

void vectors_install(void);         /* copy the vector table to RAM, add DMA1_Stream0_IRQHandler */
void hw_init(void);                 /* clocks: DMA1, ADC3 (16 MHz), TIM6; VREFINT and sensor on */
void adc3_configure_scan(void);     /* after part 1: trigger, channels, sample times */
void adc3_start(void);              /* after part 2: ADSTART, then TIM6 runs */
void factory_cal_read(factory_cal_t *cal);
void half_mark_stale(uint32_t index);   /* fill a half with 0xFFFF, in the cache and in RAM */
bool cache_demo(uint32_t *seen_without, uint32_t *seen_with);  /* see adc_hw.c */

#endif /* ADC_DMA_H */
