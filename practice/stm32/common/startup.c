/*
 * startup.c - everything between reset and main(), in C. Given.
 *
 * This is kata 14's c_startup() for real. On reset the Cortex-M7 reads two
 * words from the start of the vector table (at 0x08000000, the start of
 * flash):
 *
 *   word 0  initial stack pointer   -> _estack, the top of DTCM RAM
 *   word 1  address of Reset_Handler
 *
 * and starts running Reset_Handler with that stack. Reset_Handler then:
 *   1. SystemInit()   FPU on, clocks back to their reset values (system.c)
 *   2. copies .data from flash to RAM, zeroes .bss
 *   3. calls main()
 *
 * The other words of the table are the addresses of the exception and
 * interrupt handlers. A project defines a handler just by writing a function
 * with the right name (SysTick_Handler, USART3_IRQHandler, ...): the
 * "weak" default below is then replaced by the linker.
 */
#include <stdint.h>

#include "stm32h7xx.h"

/* Symbols defined by the linker script (stm32h735.ld). Only their ADDRESS
 * means something: &_sdata is where .data starts in RAM. */
extern uint32_t _sidata;    /* initial values of .data, in flash */
extern uint32_t _sdata;     /* .data in RAM */
extern uint32_t _edata;
extern uint32_t _sbss;      /* .bss in RAM */
extern uint32_t _ebss;
extern uint32_t _estack;    /* top of the stack (one past the last word) */

int main(void);
void Reset_Handler(void);
void Default_Handler(void);

/*
 * Default handlers. "weak" means: use this one unless another file defines
 * a function with the same name. "alias" makes them all the same function.
 */
#define WEAK_DEFAULT __attribute__((weak, alias("Default_Handler")))

void NMI_Handler(void) WEAK_DEFAULT;
void HardFault_Handler(void) WEAK_DEFAULT;
void MemManage_Handler(void) WEAK_DEFAULT;
void BusFault_Handler(void) WEAK_DEFAULT;
void UsageFault_Handler(void) WEAK_DEFAULT;
void SVC_Handler(void) WEAK_DEFAULT;
void DebugMon_Handler(void) WEAK_DEFAULT;
void PendSV_Handler(void) WEAK_DEFAULT;
void SysTick_Handler(void) WEAK_DEFAULT;

/* The interrupts the projects use. Add a line here (and in the table) for more. */
void TIM2_IRQHandler(void) WEAK_DEFAULT;
void TIM6_DAC_IRQHandler(void) WEAK_DEFAULT;
void USART3_IRQHandler(void) WEAK_DEFAULT;
void EXTI15_10_IRQHandler(void) WEAK_DEFAULT;

#define IRQ_COUNT 163u      /* STM32H735: interrupts 0..162 (see IRQn_Type in stm32h735xx.h) */

typedef void (*vector_t)(void);

/*
 * The vector table. The linker script puts section .isr_vector first in
 * flash. "used" stops the compiler from removing it: no C code refers to it.
 *
 * [16 ... 16 + IRQ_COUNT - 1] fills every interrupt entry with
 * Default_Handler, and the lines after it override the ones we use. GCC
 * warns about overriding an entry (-Woverride-init), so that warning is
 * switched off for this table only.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
__attribute__((section(".isr_vector"), used))
const vector_t g_vector_table[16u + IRQ_COUNT] = {
    [0] = (vector_t)(&_estack),         /* initial stack pointer: an address, not code */
    [1] = Reset_Handler,
    [2] = NMI_Handler,
    [3] = HardFault_Handler,
    [4] = MemManage_Handler,
    [5] = BusFault_Handler,
    [6] = UsageFault_Handler,
    [11] = SVC_Handler,
    [12] = DebugMon_Handler,
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,
    [16 ... 16u + IRQ_COUNT - 1u] = Default_Handler,
    [16 + TIM2_IRQn] = TIM2_IRQHandler,
    [16 + TIM6_DAC_IRQn] = TIM6_DAC_IRQHandler,
    [16 + USART3_IRQn] = USART3_IRQHandler,
    [16 + EXTI15_10_IRQn] = EXTI15_10_IRQHandler,
};
#pragma GCC diagnostic pop

void Reset_Handler(void)
{
    const uint32_t *src;
    uint32_t *dst;

    SystemInit();

    /* Copy .data from flash to RAM. */
    src = &_sidata;
    dst = &_sdata;
    while (dst < &_edata) {
        *dst = *src;
        dst++;
        src++;
    }

    /* Zero .bss. */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst = 0;
        dst++;
    }

    main();

    /* main() should never return on a microcontroller. If it does, stop here. */
    for (;;) {
    }
}

/*
 * An exception or interrupt with no handler of its own ends up here.
 * g_unhandled_vector is the vector number (bits 8..0 of SCB->ICSR):
 * 3 = HardFault, 15 = SysTick, 16 + n = interrupt n. In gdb:
 *     print g_unhandled_vector
 */
volatile uint32_t g_unhandled_vector;

void Default_Handler(void)
{
    g_unhandled_vector = SCB->ICSR & SCB_ICSR_VECTACTIVE_Msk;
    for (;;) {
    }
}
