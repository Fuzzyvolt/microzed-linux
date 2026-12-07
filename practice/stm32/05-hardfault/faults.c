/*
 * faults.c - the HardFault handler entry, crash triggers, and the trick that
 * lets main.c crash on purpose and carry on. Given: do not change.
 */
#include "hardfault.h"

#define XPSR_T     (1u << 24)   /* Thumb state: must be 1 to run code */
#define XPSR_ALIGN (1u << 9)    /* the CPU padded the stack by 4 bytes on entry */

fault_info_t g_fault;
static volatile bool g_fault_recover;
static uint32_t g_fault_ctx[26];   /* r4-r11, sp, lr, d8-d15: see fault_save */
static volatile uint32_t g_sink;       /* keeps the compiler from removing the triggers */

void hardfault_c(uint32_t *frame);

/*
 * The real handler. It must find the 8-word frame BEFORE any C code pushes
 * more onto the stack, so it is 5 instructions of assembly. Bit 2 of LR
 * (EXC_RETURN) says which stack the frame is on: 0 = MSP (main stack, used
 * by everything in these projects), 1 = PSP (used by RTOS tasks).
 */
__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst   lr, #4      \n"
        "ite   eq          \n"
        "mrseq r0, msp     \n"
        "mrsne r0, psp     \n"
        "b     hardfault_c \n");
}

/*
 * A tiny setjmp/longjmp. fault_save() stores the registers a C function
 * must keep (r4-r11, sp, lr and the FPU's d8-d15) and returns 0.
 * fault_resume() puts them back and makes that same fault_save() call
 * return a second time, with 1. (The C library's setjmp would also work,
 * but it pulls in the C++ unwinder, abort() and malloc().)
 */
__attribute__((naked, returns_twice)) static uint32_t fault_save(__attribute__((unused)) uint32_t *ctx)
{
    __asm volatile(
        "stmia  r0, {r4-r11}      \n"
        "mov    r2, sp            \n"
        "str    r2, [r0, #32]     \n"
        "str    lr, [r0, #36]     \n"
        "add    r1, r0, #40       \n"
        "vstmia r1, {d8-d15}      \n"
        "movs   r0, #0            \n"
        "bx     lr                \n");
}

__attribute__((naked, noreturn)) static void fault_resume(__attribute__((unused)) const uint32_t *ctx)
{
    __asm volatile(
        "add    r1, r0, #40       \n"
        "vldmia r1, {d8-d15}      \n"
        "ldmia  r0, {r4-r11}      \n"
        "ldr    r2, [r0, #32]     \n"
        "mov    sp, r2            \n"
        "ldr    lr, [r0, #36]     \n"
        "movs   r0, #1            \n"
        "bx     lr                \n");
}

/* Where a fault inside fault_try() continues: back into fault_try(). */
__attribute__((noreturn)) static void fault_trampoline(void)
{
    fault_resume(g_fault_ctx);
}

void hardfault_c(uint32_t *frame)
{
    fault_capture(frame, &g_fault);
    SCB->CFSR = SCB->CFSR;          /* the bits are "write 1 to clear" */
    SCB->HFSR = SCB->HFSR;

    if (g_fault_recover) {
        /* Change the stacked pc: when this handler returns, the CPU pops the
         * frame and goes on at fault_trampoline instead of the crash. */
        g_fault_recover = false;
        frame[6] = (uint32_t)(uintptr_t)fault_trampoline & ~1u;
        frame[7] = (frame[7] & XPSR_ALIGN) | XPSR_T;
        return;
    }

    led_set(LED_RED, true);
    fault_print(&g_fault);
    for (;;) {
        /* stopped. Attach gdb now, or press the black RESET button. */
    }
}

void fault_traps_init(void)
{
    SCB->CCR |= SCB_CCR_DIV_0_TRP_Msk;  /* without it, x / 0 quietly gives 0 */
    __DSB();
    __ISB();
}

bool fault_try(void (*trigger)(uint32_t), uint32_t marker)
{
    g_fault = (fault_info_t){ 0 };
    g_fault_recover = true;
    if (fault_save(g_fault_ctx) == 0) {
        trigger(marker);
        g_fault_recover = false;        /* it didn't crash */
        return false;
    }
    SCB->CCR &= ~SCB_CCR_UNALIGN_TRP_Msk;   /* trigger_unaligned switched it on */
    __DSB();
    __ISB();
    return true;
}

__attribute__((noinline)) void trigger_undefined(uint32_t marker)
{
    (void)marker;                   /* still in r0 at the crash: main.c checks it */
    __asm volatile("udf #0");       /* "permanently undefined": always faults */
}

__attribute__((noinline)) void trigger_bad_call(uint32_t marker)
{
    void (*volatile callback)(uint32_t) = 0;   /* "volatile": the compiler can't see it's NULL */

    callback(marker);
}

__attribute__((noinline)) void trigger_divide(uint32_t marker)
{
    volatile uint32_t zero = 0;

    g_sink = marker / zero;
}

__attribute__((noinline)) void trigger_unaligned(uint32_t marker)
{
    static uint32_t words[2];
    volatile uint32_t *odd = (volatile uint32_t *)((uintptr_t)words + 1u);

    /* The M7 normally allows unaligned 32-bit reads (they're just slower).
     * UNALIGN_TRP makes them fault. Only here: the C library uses them. */
    SCB->CCR |= SCB_CCR_UNALIGN_TRP_Msk;
    __DSB();
    __ISB();
    g_sink = *odd + marker;
}
