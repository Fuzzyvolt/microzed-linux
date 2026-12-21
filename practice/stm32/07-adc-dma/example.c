/*
 * Worked example for STM32 project 07: a sound level meter. The ADC
 * measures a microphone, the DMA stores the samples, and the main loop
 * finds the loudest sample of each half of the buffer.
 * practice/visual/adc-dma.html runs this program line by line and
 * explains it.
 *
 * It runs on the laptop, not on the board: make example
 * The registers have ST's real names, but example.h only pretends to be
 * the chip: the ADC, the DMA and the data cache.
 */
#include <stdio.h>
#include "example.h"

#define HALF 8

DMA_BUFFER uint32_t mic[2 * HALF];
volatile bool ready;

void DMA1_Stream1_IRQHandler(void)
{
    DMA1->LIFCR = DMA_LIFCR_CHTIF1
                | DMA_LIFCR_CTCIF1;
    ready = true;
}

unsigned full_half(void)
{
    if (DMA1_Stream1->NDTR > HALF) {
        return 1;
    }
    return 0;
}

unsigned loudest(const uint32_t *s)
{
    unsigned max = 0;
    for (int i = 0; i < HALF; i++) {
        if (s[i] > max) {
            max = s[i];
        }
    }
    return max;
}

void show_loudest(unsigned h)
{
    uint32_t *s = &mic[h * HALF];

    SCB_InvalidateDCache_by_Addr(
        s, HALF * sizeof(uint32_t));

    unsigned max = loudest(s);
    printf("half %u: loudest %u\n",
           h, max);
}

int main(void)
{
    mic_start(mic);

    for (int n = 0; n < 3; n++) {
        while (!ready) {
            __WFI();
        }
        ready = false;
        show_loudest(full_half());
    }
    return 0;
}
