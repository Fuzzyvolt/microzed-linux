/*
 * system_app.c - the app's SystemInit(). Given.
 *
 * The same as common/system.c, except for one line: it does NOT set VTOR.
 * common/system.c ends with SCB->VTOR = 0x08000000. In the app that would
 * point every interrupt back at the BOOTLOADER's handlers, and undo what
 * boot_jump() just did. ST's generated SystemInit() has the same line
 * (VECT_TAB_OFFSET), which is a classic bootloader bug.
 *
 * Many real apps set VTOR here to their own table, to be safe. This one
 * leaves it alone on purpose, so its checks see what YOUR boot_jump() did.
 */
#include <stdint.h>

#include "stm32h7xx.h"

uint32_t SystemCoreClock = 64000000u;

void SystemInit(void)
{
    /* 1. FPU on (coprocessors 10 and 11). */
    SCB->CPACR |= (3uL << 20) | (3uL << 22);
    __DSB();
    __ISB();

    /* 2. Clocks to 64 MHz HSI, all prescalers 1 (see common/system.c). The
     *    bootloader left them like this already; this is in case it didn't. */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u) {
    }
    RCC->CFGR = 0;
    while ((RCC->CFGR & RCC_CFGR_SWS) != 0u) {
    }
    RCC->CR &= ~RCC_CR_HSIDIV;
    while ((RCC->CR & RCC_CR_HSIDIVF) == 0u) {
    }
    RCC->CR &= ~(RCC_CR_PLL1ON | RCC_CR_PLL2ON | RCC_CR_PLL3ON);
    RCC->D1CFGR = 0;
    RCC->D2CFGR = 0;
    RCC->D3CFGR = 0;

    /* 3. VTOR: left as the bootloader set it. */
}
