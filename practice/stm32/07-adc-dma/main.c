/*
 * Project 07 - self-checks, then VDDA and the chip temperature every second.
 * Given: do not change.
 */
#include "adc_dma.h"
#include "hwcheck.h"

#define AXISRAM_START   0x24000000u
#define AXISRAM_END     0x24020000u     /* the first 128 KB, always there */
#define RATE_HALVES     125u            /* 125 halves x 16 scans = 2000 scans */
#define RATE_MS         (RATE_HALVES * SCANS_PER_HALF * 1000u / ADC_RATE_HZ)   /* = 2000 */

static factory_cal_t s_cal;

/* ---------------- printing helpers ---------------- */

static void put_i32(int32_t value)
{
    if (value < 0) {
        uart_putc('-');
        uart_put_u32(0u - (uint32_t)value);
    } else {
        uart_put_u32((uint32_t)value);
    }
}

/* 41250 -> "41.2" (one decimal, truncated) */
static void put_mdegc(int32_t mdegc)
{
    uint32_t magnitude = (mdegc < 0) ? 0u - (uint32_t)mdegc : (uint32_t)mdegc;

    if (mdegc < 0) {
        uart_putc('-');
    }
    uart_put_u32(magnitude / 1000u);
    uart_putc('.');
    uart_put_u32((magnitude / 100u) % 10u);
}

static void info_u32(const char *what, uint32_t value)
{
    uart_puts("  info  ");
    uart_puts(what);
    uart_put_u32(value);
    uart_puts("\n");
}

static void check_i32(const char *what, int32_t expected, int32_t actual)
{
    if (expected == actual) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts("expected ");
        put_i32(expected);
        uart_puts(", got ");
        put_i32(actual);
        uart_puts("\n");
    }
}

/* ---------------- plain logic first (no hardware) ---------------- */

static void check_maths(void)
{
    hw_section("part 5: maths (VREFINT_CAL 1500, TS_CAL1 774, TS_CAL2 1025: typical values)");
    hw_check_dec("vdda_mv: VREFINT reads as in the factory -> 3300", 3300u, vdda_mv(1500u, 1500u));
    hw_check_dec("vdda_mv: reads higher (1650) -> VDDA lower, 3000", 3000u, vdda_mv(1650u, 1500u));
    hw_check_dec("vdda_mv: reads lower (1375) -> 3600", 3600u, vdda_mv(1375u, 1500u));
    hw_check_dec("vdda_mv: 1501 -> 3297.8, rounded to 3298", 3298u, vdda_mv(1501u, 1500u));
    hw_check_dec("vdda_mv: raw 0 -> 0 (no division by zero)", 0u, vdda_mv(0u, 1500u));

    check_i32("temp_mdegc: TS_CAL1 at 3.3 V -> 30.000 C", 30000, temp_mdegc(774u, 3300u, 774u, 1025u));
    check_i32("temp_mdegc: TS_CAL2 at 3.3 V -> 130.000 C", 130000, temp_mdegc(1025u, 3300u, 774u, 1025u));
    check_i32("temp_mdegc: 901 -> 80597.6, rounded to 80598", 80598, temp_mdegc(901u, 3300u, 774u, 1025u));
    check_i32("temp_mdegc: 851 at VDDA 3000 (scaled to 3.3 V first)", 29855, temp_mdegc(851u, 3000u, 774u, 1025u));
    check_i32("temp_mdegc: 408 -> -115816.7, rounded away from 0", -115817, temp_mdegc(408u, 3300u, 774u, 1025u));
    check_i32("temp_mdegc: 4095 at 3600 mV (needs 64-bit maths)", 1501423, temp_mdegc(4095u, 3600u, 774u, 1025u));
    check_i32("temp_mdegc: TS_CAL2 <= TS_CAL1 -> TEMP_INVALID", TEMP_INVALID, temp_mdegc(900u, 3300u, 1025u, 774u));
}

static void check_average(void)
{
    uint16_t half[HALF_LEN];
    half_avg_t avg = { 0, 0, 0 };
    uint32_t scan;

    hw_section("part 4: half_average (a local array, no DMA)");
    for (scan = 0; scan < SCANS_PER_HALF; scan++) {
        half[scan * ADC_CHANNELS + SLOT_VREFINT] = (uint16_t)(1500u + (scan % 2u));   /* avg 1500.5 */
        half[scan * ADC_CHANNELS + SLOT_TEMP] = (uint16_t)(800u + scan);              /* avg 807.5 */
    }
    half_average(half, &avg);
    hw_check_dec("VREFINT average 1500.5 -> 1501 (rounded)", 1501u, avg.vrefint);
    hw_check_dec("temperature average 807.5 -> 808 (the other slot)", 808u, avg.temp);
    hw_check_dec("max_raw", 1501u, avg.max_raw);
    half[HALF_LEN - 1u] = 0xFFFFu;
    half_average(half, &avg);
    hw_check_u32("one stale 0xFFFF in the last slot -> max_raw 0xFFFF", 0xFFFFu, avg.max_raw);
}

static void check_halves(void)
{
    halves_t h;
    halves_t *p = &h;

    hw_section("part 3: halves (a local halves_t, no interrupt)");
    h.done = 7u;
    h.taken = 3u;
    h.overruns = 9u;
    h.out_of_order = 9u;
    halves_init(p);
    hw_check_dec("halves_init: all counters 0", 0u, h.done + h.taken + h.overruns + h.out_of_order);
    hw_check_true("nothing ready -> -1", halves_take(p) == -1);
    halves_on_irq(p, 0u);
    hw_check_true("HT -> half 0 ready", halves_take(p) == 0);
    hw_check_true("... and taken only once", halves_take(p) == -1);
    halves_on_irq(p, 1u);
    hw_check_true("TC -> half 1 ready", halves_take(p) == 1);
    halves_on_irq(p, 0u);
    halves_on_irq(p, 1u);
    hw_check_dec("HT and TC without a take in between: 1 overrun", 1u, h.overruns);
    hw_check_true("... and the take returns the newest half, 1", halves_take(p) == 1);
    hw_check_dec("no out_of_order so far", 0u, h.out_of_order);
    halves_on_irq(p, 1u);
    hw_check_dec("TC when HT was due: out_of_order 1", 1u, h.out_of_order);

    halves_init(p);
    h.done = 0xFFFFFFFEu;
    h.taken = 0xFFFFFFFEu;
    halves_on_irq(p, 0u);
    hw_check_true("done near 0xFFFFFFFF: HT -> half 0", halves_take(p) == 0);
    halves_on_irq(p, 1u);
    hw_check_true("done wraps to 0: TC -> half 1", halves_take(p) == 1);
    hw_check_dec("... with no overrun or out_of_order", 0u, h.overruns + h.out_of_order);
}

/* ---------------- the cache and the buffer ---------------- */

static void check_cache(void)
{
    uint32_t without = 0;
    uint32_t with = 0;
    bool ok;

    hw_section("the D-cache (given code: watch what it does)");
    hw_check_true("D-cache is on (SCB->CCR DC)", (SCB->CCR & SCB_CCR_DC_Msk) != 0u);
    ok = cache_demo(&without, &with);
    hw_check_true("DMA1 copied one cache line in AXI SRAM, memory to memory", ok);
    hw_check_u32("after the copy, WITHOUT invalidate: the CPU still sees the old value", 0x11111111u, without);
    hw_check_u32("after SCB_InvalidateDCache_by_Addr: the new value", 0x22222222u, with);
}

static void check_buffer(void)
{
    uintptr_t addr = (uintptr_t)g_adc_buf;

    hw_section("part 4: where g_adc_buf lives");
    uart_puts("  info  g_adc_buf is at ");
    uart_put_hex32((uint32_t)addr);
    uart_puts("\n");
    hw_check_true("it is in AXI SRAM (0x24000000..), which DMA1 can reach",
                  addr >= AXISRAM_START && addr + sizeof(g_adc_buf) <= AXISRAM_END);
    hw_check_dec("it starts on a cache line (address % 32)", 0u, (uint32_t)(addr % CACHE_LINE));
}

/* ---------------- the ADC and the DMA, set up ---------------- */

static void check_calibration(void)
{
    bool ok;
    uint32_t start;
    uint32_t cycles;
    uint32_t cr;

    hw_section("part 1: ADC3 power-up and calibration");
    start = cycles_now();
    ok = adc3_calibrate_enable();
    cycles = cycles_now() - start;
    cr = ADC3->CR;
    hw_check_true("adc3_calibrate_enable() returned true", ok);
    hw_check_true("CR: DEEPPWD = 0 (out of deep power-down)", (cr & ADC_CR_DEEPPWD) == 0u);
    hw_check_true("CR: ADVREGEN = 1 (regulator on)", (cr & ADC_CR_ADVREGEN) != 0u);
    hw_check_true("CR: ADCAL = 0 (calibration finished)", (cr & ADC_CR_ADCAL) == 0u);
    hw_check_true("CR: ADEN = 1 and ISR: ADRDY = 1 (enabled and ready)",
                  (cr & ADC_CR_ADEN) != 0u && (ADC3->ISR & ADC_ISR_ADRDY) != 0u);
    info_u32("it took (us): ", cycles / (SYSCLK_HZ / 1000000u));
    uart_puts("  info  calibration factor (CALFACT register): ");
    uart_put_hex32(ADC3->HTR2_CALFACT);
    uart_puts("\n");
}

static void check_dma_setup(void)
{
    DMA_Stream_TypeDef *stream = DMA1_Stream0;
    uint32_t cr;
    uint32_t want;

    hw_section("part 2: DMA1 stream 0 and DMAMUX (before the ADC starts)");
    dma_start();
    cr = stream->CR;
    hw_check_dec("DMAMUX1 channel 0 request = 115 (ADC3)", DMAMUX_REQ_ADC3,
                 DMAMUX1_Channel0->CCR & DMAMUX_CxCR_DMAREQ_ID);
    hw_check_u32("PAR = &ADC3->DR", (uint32_t)(uintptr_t)&ADC3->DR, stream->PAR);
    hw_check_u32("M0AR = g_adc_buf", (uint32_t)(uintptr_t)g_adc_buf, stream->M0AR);
    hw_check_dec("NDTR = 64 transfers (samples, not bytes)", ADC_BUF_LEN, stream->NDTR);
    want = DMA_SxCR_PSIZE_0 | DMA_SxCR_MSIZE_0 | DMA_SxCR_MINC | DMA_SxCR_CIRC;
    hw_check_u32("CR: 16-bit, MINC, CIRC, peripheral to memory, no PINC",
                 want, cr & (DMA_SxCR_PSIZE | DMA_SxCR_MSIZE | DMA_SxCR_MINC | DMA_SxCR_PINC
                             | DMA_SxCR_CIRC | DMA_SxCR_DIR));
    hw_check_true("CR: HTIE and TCIE (an interrupt per half)",
                  (cr & (DMA_SxCR_HTIE | DMA_SxCR_TCIE)) == (DMA_SxCR_HTIE | DMA_SxCR_TCIE));
    hw_check_true("CR: EN (the stream runs)", (cr & DMA_SxCR_EN) != 0u);
    hw_check_true("ADC3 CFGR: DMAEN and DMACFG (circular)",
                  (ADC3->CFGR & (ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG)) == (ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG));
    hw_check_u32("ADC3 CFGR: trigger still TIM6 TRGO, rising (not overwritten)",
                 (13uL << ADC_CFGR_EXTSEL_Pos) | (1uL << ADC_CFGR_EXTEN_Pos),
                 ADC3->CFGR & (ADC_CFGR_EXTSEL | ADC_CFGR_EXTEN));
    hw_check_dec("NVIC: DMA1 stream 0 interrupt enabled", 1u, NVIC_GetEnableIRQ(DMA1_Stream0_IRQn));
}

/* ---------------- live ---------------- */

static void check_live(void)
{
    half_avg_t avg = { 0, 0, 0 };
    halves_t snap;
    uint32_t start_done;
    uint32_t start_ms;
    uint32_t elapsed = 0;
    uint32_t reads = 0;
    uint32_t wrong_half = 0;
    uint32_t stale = 0;
    int32_t expect = -1;
    uint32_t vdda;
    int32_t temp;

    hw_section("live: TIM6 -> ADC3 -> DMA -> your interrupt -> your half_read");
    start_ms = tick_ms();
    start_done = g_halves.done;
    while (g_halves.done == start_done && (uint32_t)(tick_ms() - start_ms) < 200u) {
    }
    hw_check_true("a half arrived within 200 ms", g_halves.done != start_done);
    (void)halves_take(&g_halves);

    /* 2 seconds: read every half as it comes, and time 125 halves. */
    start_done = g_halves.done;
    start_ms = tick_ms();
    while ((uint32_t)(tick_ms() - start_ms) < RATE_MS + 1000u) {
        int32_t idx = halves_take(&g_halves);

        if (idx >= 0) {
            half_read((uint32_t)idx, &avg);
            if (avg.max_raw > ADC_RAW_MAX) {
                stale++;
            }
            if (expect >= 0 && idx != expect) {
                wrong_half++;
            }
            expect = 1 - idx;
            half_mark_stale((uint32_t)idx);
            reads++;
        }
        if (g_halves.done - start_done >= RATE_HALVES) {
            elapsed = tick_ms() - start_ms;
            break;
        }
    }
    snap = g_halves;        /* before printing: printing takes longer than a half */

    hw_check_range("125 halves (2000 scans at 1 kHz) took 2000 ms (+-3) by tick_ms", RATE_MS - 3u,
                   RATE_MS + 3u, elapsed);
    hw_check_range("the main loop read (almost) every half", RATE_HALVES - 1u, RATE_HALVES + 1u, reads);
    hw_check_dec("halves_take alternated 0, 1, 0, 1", 0u, wrong_half);
    hw_check_dec("interrupt: HT and TC alternated (out_of_order)", 0u, snap.out_of_order);
    hw_check_dec("no overruns: every half was taken in time", 0u, snap.overruns);
    hw_check_dec("no DMA transfer errors (TEIF0)", 0u, g_dma_errors);
    hw_check_true("ADC3 never overran (ISR OVR = 0)", (ADC3->ISR & ADC_ISR_OVR) == 0u);
    hw_check_dec("no stale samples (> 4095): the cache was invalidated before each read", 0u, stale);

    uart_puts("  info  factory: VREFINT_CAL ");
    uart_put_u32(s_cal.vrefint);
    uart_puts(", TS_CAL1 ");
    uart_put_u32(s_cal.ts1);
    uart_puts(", TS_CAL2 ");
    uart_put_u32(s_cal.ts2);
    uart_puts(s_cal.scaled ? "  (looked 16-bit: scaled to 12. Please report this.)\n" : "\n");
    uart_puts("  info  last half: VREFINT ");
    uart_put_u32(avg.vrefint);
    uart_puts(", temperature ");
    uart_put_u32(avg.temp);
    uart_puts(" (raw averages)\n");

    vdda = vdda_mv(avg.vrefint, s_cal.vrefint);
    temp = temp_mdegc(avg.temp, vdda, s_cal.ts1, s_cal.ts2);
    uart_puts("  info  VDDA ");
    uart_put_u32(vdda);
    uart_puts(" mV, chip temperature ");
    put_mdegc(temp);
    uart_puts(" C\n");
    hw_check_range("VDDA from VREFINT: 3.3 V +-5 % (mV)", 3135u, 3465u, vdda);
    hw_check_true("chip temperature between 15 and 70 C", temp >= 15000 && temp <= 70000);
}

static void check_overrun_detect(void)
{
    uint32_t before;

    hw_section("overrun detection: the main loop is busy for 40 ms");
    (void)halves_take(&g_halves);           /* catch up after the printing */
    before = g_halves.overruns;
    tick_wait_ms(40);                       /* 2 or 3 halves fill, none taken */
    hw_check_range("2 or 3 halves without a take: 1 or 2 overruns", 1u, 2u, g_halves.overruns - before);
    (void)halves_take(&g_halves);
}

int main(void)
{
    uint32_t next_ms;
    uint32_t stale_halves = 0;
    uint32_t halves_seen = 0;
    uint32_t overruns_before;
    bool skip_invalidate = false;
    half_avg_t avg = { 0, 0, 0 };

    vectors_install();                      /* before anything enables an interrupt */
    uart_init();
    led_init();
    tick_init();
    cycles_init();
    SCB_EnableDCache();                     /* common/system.c leaves it off */
    uart_puts("\n\n######## Project 07 - ADC, DMA double buffer and the D-cache\n");

    check_maths();
    check_average();
    check_halves();
    hw_init();
    factory_cal_read(&s_cal);
    check_cache();
    check_buffer();
    check_calibration();
    adc3_configure_scan();
    check_dma_setup();
    adc3_start();
    check_live();
    check_overrun_detect();
    hw_summary();

    led_set(LED_RED, g_hw_checks_failed != 0);
    uart_puts("\nEvery second: VDDA and the chip temperature. Put a finger on the chip.\n"
              "Press n to read WITHOUT the invalidate, i to put it back.\n");
    (void)halves_take(&g_halves);
    overruns_before = g_halves.overruns;
    next_ms = tick_ms() + 1000u;
    for (;;) {
        int32_t idx = halves_take(&g_halves);
        int c = uart_try_getc();

        if (idx >= 0) {
            if (skip_invalidate) {
                half_average(&g_adc_buf[(uint32_t)idx * HALF_LEN], &avg);
            } else {
                half_read((uint32_t)idx, &avg);
            }
            if (avg.max_raw > ADC_RAW_MAX) {
                stale_halves++;
            }
            half_mark_stale((uint32_t)idx);
            halves_seen++;
        }
        if (c == 'n') {
            skip_invalidate = true;
        } else if (c == 'i') {
            skip_invalidate = false;
        }
        if ((int32_t)(tick_ms() - next_ms) >= 0) {
            uint32_t vdda = vdda_mv(avg.vrefint, s_cal.vrefint);

            next_ms += 1000u;
            uart_puts(skip_invalidate ? "[no invalidate] " : "");
            uart_puts("VDDA ");
            uart_put_u32(vdda);
            uart_puts(" mV, ");
            put_mdegc(temp_mdegc(avg.temp, vdda, s_cal.ts1, s_cal.ts2));
            uart_puts(" C, halves ");
            uart_put_u32(halves_seen);
            uart_puts(", stale ");
            uart_put_u32(stale_halves);
            uart_puts(", overruns ");
            uart_put_u32(g_halves.overruns - overruns_before);
            uart_puts("\n");
            halves_seen = 0;
            stale_halves = 0;
            led_toggle(LED_GREEN);
        }
    }
}
