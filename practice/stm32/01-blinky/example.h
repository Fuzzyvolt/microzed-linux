/*
 * The pretend chip for example.c. Given: you don't need to read this.
 *
 * On the laptop there are no registers, so plain variables play them, with
 * ST's names. chip_port() plays the hardware of port E, and chip_sleep()
 * plays SysTick: it lets the time pass until the next interrupt.
 * What is left out: all other registers, and what the pins are wired to.
 */
#ifndef EXAMPLE_H
#define EXAMPLE_H

#ifdef __arm__
#include "stm32h7xx.h"      /* the real thing, from ST */
#else

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* The same names and bits as in ST's and ARM's headers. */
typedef struct { volatile uint32_t MODER, ODR, BSRR; } GPIO_TypeDef;
typedef struct { volatile uint32_t AHB4ENR; } RCC_TypeDef;
typedef struct { volatile uint32_t CTRL, LOAD, VAL; } SysTick_Type;

#define RCC_AHB4ENR_GPIOEEN         (1u << 4)
#define SysTick_CTRL_ENABLE_Msk     (1u << 0)
#define SysTick_CTRL_TICKINT_Msk    (1u << 1)
#define SysTick_CTRL_CLKSOURCE_Msk  (1u << 2)

static GPIO_TypeDef chip_gpioe = { .MODER = 0xFFFFFFFFu };  /* after reset: every pin 11 */
static RCC_TypeDef  chip_rcc;
static SysTick_Type chip_systick;
static uint64_t     chip_cycles;                            /* CPU clocks since the start */

/* Port E: do what the last write asked for, and print every pin that changes.
 * Without its clock the port ignores writes, so the old values come back. */
static void chip_port(void)
{
    static uint32_t moder = 0xFFFFFFFFu, odr;
    static int shown[16];                   /* 0: nothing yet, 1: LOW, 2: HIGH */

    if ((chip_rcc.AHB4ENR & RCC_AHB4ENR_GPIOEEN) != 0u) {
        moder = chip_gpioe.MODER;
        odr = (chip_gpioe.ODR & ~(chip_gpioe.BSRR >> 16)) | (chip_gpioe.BSRR & 0xFFFFu);
    }
    chip_gpioe.MODER = moder;
    chip_gpioe.ODR = odr;
    chip_gpioe.BSRR = 0;

    for (unsigned pin = 0; pin < 16u; pin++) {
        int level = (odr >> pin & 1u) != 0u ? 2 : 1;
        if ((moder >> (pin * 2u) & 3u) == 1u && level != shown[pin]) {
            shown[pin] = level;
            printf("%3u ms  PE%u %s\n", (unsigned)(chip_cycles / 64000u), pin, level == 2 ? "HIGH" : "LOW");
        }
    }
}

/* Sleep until SysTick reaches 0, then call the interrupt handler. */
void SysTick_Handler(void);
static void chip_sleep(void)
{
    chip_port();
    if ((chip_systick.CTRL & 7u) != 7u) {
        printf("asleep forever: SysTick isn't running\n");
        exit(1);
    }
    chip_cycles += (chip_systick.LOAD & 0xFFFFFFu) + 1u;    /* 24 bits, counts LOAD..0 */
    SysTick_Handler();
    chip_port();
}

/* chip_port() first: finish the previous write before the next one. */
#define GPIOE    (chip_port(), &chip_gpioe)
#define RCC      (chip_port(), &chip_rcc)
#define SysTick  (&chip_systick)
#define __WFI()  chip_sleep()

#endif /* __arm__ */
#endif /* EXAMPLE_H */
