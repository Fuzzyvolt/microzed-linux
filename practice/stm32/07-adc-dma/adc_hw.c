/*
 * adc_hw.c - project 07's boilerplate: clocks, the timer, the ADC scan,
 * the factory calibration values, and the cache demo. Given: do not change.
 * Read it: it's the half of the setup you don't write.
 */
#include "adc_dma.h"

/* ---------------- the vector table, in RAM ----------------
 *
 * common/startup.c's table in flash has entries only for the interrupts the
 * earlier projects use. Here we need DMA1 stream 0 too. Flash can't be
 * written like RAM, so copy the table to RAM, fill in our entry, and tell
 * the CPU where the new table is (SCB->VTOR). The table must be aligned to
 * its size rounded up to a power of two: 179 entries x 4 bytes -> 1024.
 */
#define VECTOR_COUNT (16u + 163u)   /* 16 + IRQ_COUNT, as in common/startup.c */

typedef void (*vector_t)(void);

static vector_t s_ram_vectors[VECTOR_COUNT] __attribute__((aligned(1024)));

void vectors_install(void)
{
    const vector_t *flash_table = (const vector_t *)SCB->VTOR;
    uint32_t primask = __get_PRIMASK();
    uint32_t i;

    __disable_irq();
    for (i = 0; i < VECTOR_COUNT; i++) {
        s_ram_vectors[i] = flash_table[i];
    }
    s_ram_vectors[16u + (uint32_t)DMA1_Stream0_IRQn] = DMA1_Stream0_IRQHandler;
    __DSB();
    SCB->VTOR = (uint32_t)(uintptr_t)s_ram_vectors;
    __DSB();
    __ISB();
    __set_PRIMASK(primask);
}

/* ---------------- clocks, ADC3 common, TIM6 ---------------- */

#define SENSOR_START_US 50u         /* temperature sensor start-up: 26 us in ST's LL driver */
#define EXTSEL_TIM6_TRGO 13u        /* ADC external trigger 13 = TIM6 TRGO (RM0468, ADC interconnection) */

void hw_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;     /* DMA1 (and DMAMUX1) */
    RCC->AHB4ENR |= RCC_AHB4ENR_ADC3EN;     /* ADC3 sits on AHB4, in the D3 domain */
    RCC->APB1LENR |= RCC_APB1LENR_TIM6EN;
    (void)RCC->APB1LENR;

    /* The ADC's kernel clock: per_ck, which is the HSI (64 MHz) by default.
     * The reset choice, PLL2, is off in this track. We don't use the kernel
     * clock (CKMODE below picks the bus clock), but it costs nothing to have. */
    RCC->D3CCIPR = (RCC->D3CCIPR & ~RCC_D3CCIPR_ADCSEL) | RCC_D3CCIPR_ADCSEL_1;

    /* ADC3_COMMON->CCR, while ADC3 is still disabled:
     *   CKMODE = 11  synchronous clock, AHB clock / 4 = 16 MHz. Without a
     *                clock the ADC can't calibrate: ADCAL would never clear.
     *   VREFEN       connect VREFINT to channel 18
     *   TSEN         switch on the temperature sensor, channel 17 */
    ADC3_COMMON->CCR = (3uL << ADC_CCR_CKMODE_Pos) | ADC_CCR_VREFEN | ADC_CCR_TSEN;
    cycles_wait(SENSOR_START_US * (SYSCLK_HZ / 1000000u));

    /* TIM6: 64 MHz / 64 = 1 MHz, / 1000 = 1 kHz. MMS = 010: every update
     * event is sent out on TRGO, to the ADC. Started by adc3_start(). */
    TIM6->CR1 = 0;
    TIM6->PSC = (PCLK1_HZ / 1000000u) - 1u;
    TIM6->ARR = (1000000u / ADC_RATE_HZ) - 1u;
    TIM6->EGR = TIM_EGR_UG;                 /* load PSC now (it is buffered) */
    TIM6->SR = 0;
    TIM6->CR2 = TIM_CR2_MMS_1;              /* after UG, so UG doesn't trigger the ADC */
}

void adc3_configure_scan(void)
{
    uint32_t cfgr = ADC3->CFGR;

    /* 12 bits (RES = 00), right aligned, one scan per rising edge of TIM6
     * TRGO (EXTEN = 01), not continuous. OVRMOD = 0: on an overrun the old
     * result stays and OVR is set, so data loss is visible. DMAEN and DMACFG
     * stay 0 here: dma_start() sets them. */
    cfgr &= ~(ADC3_CFGR_DMAEN | ADC3_CFGR_DMACFG | ADC3_CFGR_RES | ADC3_CFGR_ALIGN |
              ADC_CFGR_EXTSEL | ADC_CFGR_EXTEN | ADC_CFGR_OVRMOD | ADC_CFGR_CONT | ADC_CFGR_DISCEN);
    cfgr |= (EXTSEL_TIM6_TRGO << ADC_CFGR_EXTSEL_Pos) | (1uL << ADC_CFGR_EXTEN_Pos);
    ADC3->CFGR = cfgr;

    /* The scan: L = 1 means 2 conversions. Rank 1 VREFINT, rank 2 temperature. */
    ADC3->SQR1 = (1uL << ADC_SQR1_L_Pos)
                 | (ADC_CH_VREFINT << ADC_SQR1_SQ1_Pos)
                 | (ADC_CH_TEMP << ADC_SQR1_SQ2_Pos);

    /* Sample time 111 = 640.5 ADC clocks = 40 us at 16 MHz, for both. The
     * internal channels have a high source impedance and need several us
     * (datasheet: tS_temp, tS_vrefint). One scan takes about 82 us, well
     * under the 1 ms between triggers. */
    ADC3->SMPR2 = (7uL << ADC_SMPR2_SMP17_Pos) | (7uL << ADC_SMPR2_SMP18_Pos);
}

void adc3_start(void)
{
    ADC3->ISR = ADC_ISR_OVR | ADC_ISR_EOC | ADC_ISR_EOS;    /* old flags off (write 1 to clear) */
    ADC3->CR = ADC_CR_ADVREGEN | ADC_CR_ADSTART;            /* arm: now each trigger starts a scan */
    TIM6->CR1 = TIM_CR1_CEN;
}

/* ---------------- factory calibration values ----------------
 * Datasheet DS13313, "Temperature sensor calibration values" and "Internal
 * reference voltage calibration values". 16-bit words in system memory,
 * read-only. On the STM32H72x/H73x they are 12-bit results of ADC3; on the
 * H74x they are 16-bit. If they look 16-bit, scale them, and main.c says so. */
#define VREFINT_CAL_ADDR ((const volatile uint16_t *)0x1FF1E860u)
#define TS_CAL1_ADDR     ((const volatile uint16_t *)0x1FF1E820u)
#define TS_CAL2_ADDR     ((const volatile uint16_t *)0x1FF1E840u)

void factory_cal_read(factory_cal_t *cal)
{
    cal->vrefint = *VREFINT_CAL_ADDR;
    cal->ts1 = *TS_CAL1_ADDR;
    cal->ts2 = *TS_CAL2_ADDR;
    cal->scaled = false;
    if (cal->vrefint > ADC_RAW_MAX || cal->ts1 > ADC_RAW_MAX || cal->ts2 > ADC_RAW_MAX) {
        cal->vrefint >>= 4;
        cal->ts1 >>= 4;
        cal->ts2 >>= 4;
        cal->scaled = true;
    }
}

/* ---------------- stale marks ----------------
 * After the main loop has read a half, main.c fills it with 0xFFFF (never
 * an ADC result) and cleans those cache lines, so the marks are in the cache
 * AND in RAM. The DMA then overwrites the RAM with new samples. If the next
 * read of that half forgets the invalidate, it gets the marks from the cache:
 * a forgotten invalidate becomes visible instead of quietly giving you
 * old, plausible numbers. */
void half_mark_stale(uint32_t index)
{
    uint16_t *half = &g_adc_buf[index * HALF_LEN];
    uint32_t i;

    for (i = 0; i < HALF_LEN; i++) {
        half[i] = 0xFFFFu;
    }
    SCB_CleanDCache_by_Addr(half, (int32_t)HALF_BYTES);
}

/* ---------------- the cache demo ----------------
 * One cache line, copied by DMA1 stream 1 in memory-to-memory mode, so the
 * effect is certain and doesn't depend on your code:
 *
 *   1. CPU writes OLD into dst and NEW into src, then cleans both lines:
 *      RAM now holds them too, and the lines stay in the cache.
 *      (Without the clean of src, the DMA would copy whatever src's RAM
 *      held before: the CPU's writes were only in the cache.)
 *   2. The DMA copies src -> dst, RAM to RAM. The cache doesn't see it.
 *   3. CPU reads dst: the cache still has OLD.      -> *seen_without
 *   4. Invalidate dst's line, read again: NEW.       -> *seen_with
 */
#define DEMO_WORDS (CACHE_LINE / 4u)
#define DEMO_OLD   0x11111111u
#define DEMO_NEW   0x22222222u
#define DEMO_TIMEOUT_CYCLES 64000u      /* 1 ms */

static uint32_t s_demo_src[DEMO_WORDS] __attribute__((section(".dma_buffer"), aligned(CACHE_LINE)));
static uint32_t s_demo_dst[DEMO_WORDS] __attribute__((section(".dma_buffer"), aligned(CACHE_LINE)));

bool cache_demo(uint32_t *seen_without, uint32_t *seen_with)
{
    DMA_Stream_TypeDef *stream = DMA1_Stream1;
    const uint32_t flags = DMA_LIFCR_CFEIF1 | DMA_LIFCR_CDMEIF1 | DMA_LIFCR_CTEIF1
                           | DMA_LIFCR_CHTIF1 | DMA_LIFCR_CTCIF1;
    uint32_t start;
    bool done;
    uint32_t i;

    for (i = 0; i < DEMO_WORDS; i++) {
        s_demo_dst[i] = DEMO_OLD;
        s_demo_src[i] = DEMO_NEW;
    }
    SCB_CleanDCache_by_Addr(s_demo_dst, (int32_t)sizeof(s_demo_dst));
    SCB_CleanDCache_by_Addr(s_demo_src, (int32_t)sizeof(s_demo_src));

    stream->CR = 0;
    while ((stream->CR & DMA_SxCR_EN) != 0u) {
    }
    DMA1->LIFCR = flags;
    DMAMUX1_Channel1->CCR = 0;              /* memory to memory: no request line */
    stream->PAR = (uint32_t)(uintptr_t)s_demo_src;      /* memory-to-memory: from PAR... */
    stream->M0AR = (uint32_t)(uintptr_t)s_demo_dst;     /* ...to M0AR */
    stream->NDTR = DEMO_WORDS;
    stream->FCR = DMA_SxFCR_DMDIS | DMA_SxFCR_FTH;      /* memory-to-memory needs the FIFO */
    stream->CR = DMA_SxCR_DIR_1 | DMA_SxCR_PINC | DMA_SxCR_MINC | DMA_SxCR_PSIZE_1 | DMA_SxCR_MSIZE_1;
    stream->CR |= DMA_SxCR_EN;

    start = cycles_now();
    while ((DMA1->LISR & (DMA_LISR_TCIF1 | DMA_LISR_TEIF1)) == 0u
           && (uint32_t)(cycles_now() - start) < DEMO_TIMEOUT_CYCLES) {
    }
    done = (DMA1->LISR & (DMA_LISR_TCIF1 | DMA_LISR_TEIF1)) == DMA_LISR_TCIF1;
    DMA1->LIFCR = flags;

    *seen_without = ((volatile uint32_t *)s_demo_dst)[0];
    SCB_InvalidateDCache_by_Addr(s_demo_dst, (int32_t)sizeof(s_demo_dst));
    *seen_with = ((volatile uint32_t *)s_demo_dst)[0];
    return done;
}
