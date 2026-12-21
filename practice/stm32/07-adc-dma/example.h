/*
 * example.h - the pretend chip for example.c. Given: you don't write this.
 *
 * On the laptop there is no ADC, no DMA and no data cache you can switch on.
 * Here they are plain variables with ST's names, and a few small functions
 * that do what the hardware does:
 *
 *   sound[]  --"ADC"-->  sample  --"DMA"-->  chip_ram[]  --"cache"-->  mic[]
 *
 * mic[] in example.c is what the CPU sees: its cached copy. The DMA writes
 * chip_ram[]. The two differ until you invalidate, like on the real chip.
 *
 * Simpler than the real chip:
 *   - time only passes in __WFI(), never while your code works
 *   - an invalidate copies the new data at once. The real one throws the old
 *     copy away, and the next read fetches the new data.
 */
#ifndef EXAMPLE_H
#define EXAMPLE_H

#include <stdbool.h>
#include <stdint.h>

/* In memory the DMA can reach, and starting on a cache line (32 bytes). */
#define DMA_BUFFER __attribute__((section(".dma_buffer"), aligned(32)))

void DMA1_Stream1_IRQHandler(void);     /* in example.c */

#ifdef __arm__          /* ---- a real chip: ST's register names ---- */

#include "stm32h7xx.h"
void mic_start(uint32_t *buffer);       /* timer, ADC and DMA: not written here */

#else                   /* ---- the laptop: the pretend chip ---- */

#include <stdio.h>
#include <stdlib.h>

#define CHIP_SAMPLES 16u        /* two halves of 8 samples */
#define CHIP_LINE    8u         /* a cache line: 32 bytes, 8 samples of 4 bytes */

/* The registers example.c uses. */
typedef struct { volatile uint32_t LISR, LIFCR; } DMA_TypeDef;
typedef struct { volatile uint32_t NDTR; } DMA_Stream_TypeDef;
static DMA_TypeDef chip_dma1;
static DMA_Stream_TypeDef chip_stream1;
#define DMA1             (&chip_dma1)
#define DMA1_Stream1     (&chip_stream1)
#define DMA_LISR_HTIF1   (1u << 10)     /* half transfer: the first half is full */
#define DMA_LISR_TCIF1   (1u << 11)     /* transfer complete: the second half too */
#define DMA_LIFCR_CHTIF1 (1u << 10)     /* write 1 here to clear the flag */
#define DMA_LIFCR_CTCIF1 (1u << 11)

static uint32_t chip_ram[CHIP_SAMPLES]; /* the real RAM */
static uint32_t *chip_view;             /* what the CPU sees: mic[] */
static bool chip_cached[2];             /* is there a copy of this line in the cache? */

/* The sound, already as ADC numbers: 0 is silence, 4095 the loudest possible. */
static const uint16_t sound[] = {
    120, 310, 450, 512, 380, 210,  90,  60,     /* a voice */
     75, 260, 640, 935, 820, 410, 150,  80,     /* a door slams */
     70,  95, 130, 240, 205, 160, 110,  85,     /* quieter */
     90, 180, 420, 705, 560, 300, 140, 100,
     40,  55,  72,  88,  80,  66,  52,  45,     /* almost silent */
     60, 125, 210, 330, 270, 190, 105,  70
};

/* The cache fetches one line from RAM. */
static inline void chip_fetch(unsigned line)
{
    for (unsigned i = line * CHIP_LINE; i < (line + 1u) * CHIP_LINE; i++) {
        chip_view[i] = chip_ram[i];
    }
    chip_cached[line] = true;
}

/* One tick of the timer: the ADC measures, the DMA stores the result. */
static inline void chip_sample(void)
{
    static unsigned next;

    chip_ram[CHIP_SAMPLES - DMA1_Stream1->NDTR] = sound[next];
    next = (next + 1u) % (sizeof(sound) / sizeof(sound[0]));

    DMA1_Stream1->NDTR--;                       /* NDTR counts down */
    if (DMA1_Stream1->NDTR == CHIP_SAMPLES / 2u) {
        DMA1->LISR |= DMA_LISR_HTIF1;
    } else if (DMA1_Stream1->NDTR == 0u) {
        DMA1_Stream1->NDTR = CHIP_SAMPLES;      /* circular: back to the start */
        DMA1->LISR |= DMA_LISR_TCIF1;
    }
}

static inline void mic_start(uint32_t *buffer)
{
    chip_view = buffer;
    DMA1_Stream1->NDTR = CHIP_SAMPLES;
}

/* Sleep until the next interrupt: samples go by until a half is full. */
static inline void chip_sleep(void)
{
    while ((DMA1->LISR & (DMA_LISR_HTIF1 | DMA_LISR_TCIF1)) == 0u) {
        chip_sample();
    }
    /* The first time you read a line it isn't in the cache yet, so you get
     * the new data anyway. From then on there's a copy, and it gets old. */
    for (unsigned line = 0; line < 2u; line++) {
        if (!chip_cached[line] && (DMA1->LISR & (DMA_LISR_HTIF1 << line)) != 0u) {
            chip_fetch(line);
        }
    }
    DMA1_Stream1_IRQHandler();
    DMA1->LISR &= ~DMA1->LIFCR;
    DMA1->LIFCR = 0;
    if ((DMA1->LISR & (DMA_LISR_HTIF1 | DMA_LISR_TCIF1)) != 0u) {
        printf("A flag is still set: the real chip would run the interrupt again\n"
               "at once, forever, and main would never continue.\n");
        exit(1);
    }
}
#define __WFI() chip_sleep()

/* Whole lines only, like the real one. */
static inline void SCB_InvalidateDCache_by_Addr(volatile void *addr, int32_t bytes)
{
    uint32_t first = (uint32_t)((volatile uint32_t *)addr - chip_view);

    for (uint32_t i = first / CHIP_LINE; i * CHIP_LINE * 4u < first * 4u + (uint32_t)bytes; i++) {
        if (i < CHIP_SAMPLES / CHIP_LINE) {
            chip_fetch(i);
        }
    }
}

#endif /* __arm__ */
#endif /* EXAMPLE_H */
