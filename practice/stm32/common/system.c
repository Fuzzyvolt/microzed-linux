/*
 * system.c - SystemInit(): the first thing Reset_Handler calls. Given.
 *
 * Every project in this track runs from the internal 64 MHz HSI oscillator,
 * with no PLL and every bus prescaler at 1:
 *
 *   HSI 64 MHz -> SYSCLK -> CPU, AHB, APB1..4 all at 64 MHz
 *
 * That is the chip's own reset state, so why set it again? Because a
 * debugger may have changed it: OpenOCD's "reset init" for this board
 * switches to a 192 MHz PLL before it writes the flash. Without this,
 * a program started from the debugger would run its SysTick and UART
 * three times too fast. ST's own SystemInit() does the same reset.
 *
 * What this file never touches: the power supply configuration (PWR->CR3).
 * On the STM32H7 it can be written only once after power-on, and a value
 * that doesn't match the board's wiring locks the chip until a recovery
 * with STM32CubeProgrammer. The default works for 64 MHz; ST's own
 * examples for this board don't change it either.
 */
#include <stdint.h>

#include "stm32h7xx.h"

uint32_t SystemCoreClock = 64000000u;

void SystemInit(void)
{
    /* 1. FPU: give the CPU full access to coprocessors 10 and 11 (the FPU).
     *    Must happen before the first floating-point instruction. */
    SCB->CPACR |= (3uL << 20) | (3uL << 22);
    __DSB();
    __ISB();

    /* 2. Clocks back to the reset state. */
    RCC->CR |= RCC_CR_HSION;                        /* HSI on (it normally is) */
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u) {
    }
    RCC->CFGR = 0;                                  /* system clock = HSI, MCO off */
    while ((RCC->CFGR & RCC_CFGR_SWS) != 0u) {      /* wait until the switch is done */
    }
    RCC->CR &= ~RCC_CR_HSIDIV;                      /* HSI divider /1: 64 MHz */
    while ((RCC->CR & RCC_CR_HSIDIVF) == 0u) {
    }
    RCC->CR &= ~(RCC_CR_PLL1ON | RCC_CR_PLL2ON | RCC_CR_PLL3ON);
    RCC->D1CFGR = 0;                                /* CPU, AHB, APB3 at /1 */
    RCC->D2CFGR = 0;                                /* APB1, APB2 at /1 */
    RCC->D3CFGR = 0;                                /* APB4 at /1 */

    /* 3. The vector table is at the start of flash. */
    SCB->VTOR = FLASH_BANK1_BASE;
    __DSB();
}
