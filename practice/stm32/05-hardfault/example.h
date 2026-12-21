/*
 * example.h - what example.c needs from the chip. Given, and not shown on the page.
 *
 * On the laptop there is no Cortex-M7, so the second half of this file pretends to
 * be one: SysTick is a plain struct, and chip_work() plays the clock. The names, the
 * bits and the order of the 8 words in the frame are those of the real chip.
 */
#ifndef EXAMPLE_H
#define EXAMPLE_H

#include <stdint.h>

void filter(void);
void display(void);
void on_tick(const uint32_t *frame);

#ifdef __arm__          /* ---- the real chip ---- */

#include "stm32h7xx.h"

/* Where the code of a function starts. Bit 0 of its address is only the Thumb marker. */
#define START(function) ((uint32_t)(uintptr_t)(function) & ~1u)

/* One piece of work: a loop that keeps the CPU busy long enough for the timer to catch it. */
#define WORK() do { for (int n = 0; n < 10000; n++) { __NOP(); } } while (0)

/*
 * The timer's handler. Like HardFault_Handler in faults.c, it must find the frame
 * before C code pushes more onto the stack, so it is 5 instructions of assembly.
 */
__attribute__((naked)) void SysTick_Handler(void)
{
    __asm volatile(
        "tst   lr, #4   \n"
        "ite   eq       \n"
        "mrseq r0, msp  \n"
        "mrsne r0, psp  \n"
        "b     on_tick  \n");
}

#else                   /* ---- the pretend chip ---- */

#include <string.h>

#define SysTick_CTRL_ENABLE_Msk     (1u << 0)
#define SysTick_CTRL_TICKINT_Msk    (1u << 1)
#define SysTick_CTRL_CLKSOURCE_Msk  (1u << 2)

static struct { uint32_t CTRL, LOAD, VAL; } chip_systick;
#define SysTick (&chip_systick)

/* ARM's own function does the same: a tick every `cycles` clock cycles. */
static inline uint32_t SysTick_Config(uint32_t cycles)
{
    SysTick->LOAD = cycles - 1u;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
    return 0;
}

/* Made-up addresses: where the three functions start in the pretend flash. */
static inline uint32_t chip_start(const char *function)
{
    return strcmp(function, "filter") == 0 ? 0x08000300u
         : strcmp(function, "display") == 0 ? 0x08000310u
         : 0x08000320u;     /* main */
}
#define START(function) chip_start(#function)

/*
 * One piece of work takes 22000 clock cycles here. When enough cycles have passed,
 * the timer interrupts: a real chip pushes these 8 words on the stack by itself, and
 * this function fills them in.
 */
#define WORK() chip_work(__func__)

static inline void chip_work(const char *function)
{
    static uint32_t cycles;

    cycles += 22000u;
    if ((SysTick->CTRL & SysTick_CTRL_ENABLE_Msk) != 0u && cycles > SysTick->LOAD) {
        const uint32_t frame[8] = {
            0, 0, 0, 0,                     /* r0 r1 r2 r3 */
            0,                              /* r12 */
            chip_start("main") + 0x21u,     /* lr: back to main */
            chip_start(function) + 4u,      /* pc: inside the function that was running */
            0x01000000u                     /* xpsr: only the T bit */
        };

        cycles -= SysTick->LOAD + 1u;
        on_tick(frame);
    }
}

#endif
#endif /* EXAMPLE_H */
