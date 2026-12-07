/*
 * Project 11 - the app the bootloader starts. Given: do not change.
 *
 * Built twice, once per slot (app/slot_a.ld, app/slot_b.ld). The Makefile
 * passes APP_SLOT_ADDR and APP_VERSION. The app prints its version, checks
 * what the bootloader left behind, then blinks green: slowly from slot A,
 * fast from slot B.
 */
#include "board.h"
#include "bootloader.h"
#include "cycles.h"
#include "hwcheck.h"

#ifndef APP_SLOT_ADDR
#error "build with -DAPP_SLOT_ADDR=... (the Makefile does)"
#endif
#ifndef APP_VERSION
#error "build with -DAPP_VERSION=... (the Makefile does)"
#endif

typedef void (*vector_t)(void);
extern const vector_t g_vector_table[];     /* common/startup.c */
extern uint32_t _sstack, _estack;           /* sections.ld */

/* What the CPU looked like when main() started. */
typedef struct {
    uint32_t vtor;
    uint32_t msp;
    uint32_t primask;
    uint32_t systick_ctrl;
} entry_state_t;

static void print_version(uint32_t version)
{
    uart_put_u32(version >> 16);
    uart_putc('.');
    uart_put_u32((version >> 8) & 0xFFu);
    uart_putc('.');
    uart_put_u32(version & 0xFFu);
}

static char slot_name(void)
{
    return (APP_SLOT_ADDR == SLOT_A_ADDR) ? 'A' : 'B';
}

/* fw_version from the image header in front of this app (little-endian). */
static uint32_t header_version(void)
{
    const volatile uint8_t *p = (const volatile uint8_t *)(uintptr_t)(APP_SLOT_ADDR + 8u);

    return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[0];
}

static void print_state(const entry_state_t *s)
{
    uart_puts("At main(): VTOR ");
    uart_put_hex32(s->vtor);
    uart_puts(", MSP ");
    uart_put_hex32(s->msp);
    uart_puts(", PRIMASK ");
    uart_put_u32(s->primask);
    uart_puts(", SysTick CTRL ");
    uart_put_hex32(s->systick_ctrl);
    uart_puts("\n");
}

static void check_handover(const entry_state_t *s)
{
    uint32_t table = (uint32_t)(uintptr_t)g_vector_table;
    uint32_t stack_bottom = (uint32_t)(uintptr_t)&_sstack;
    uint32_t stack_top = (uint32_t)(uintptr_t)&_estack;

    hw_section("what the bootloader left behind");
    hw_check_u32("the linker put the vector table at slot + 0x400", APP_SLOT_ADDR + APP_VECTORS_OFFSET, table);
    hw_check_u32("VTOR = this app's vector table", table, s->vtor);
    hw_check_true("SP started on this app's stack (MSP was loaded from vectors[0])",
                  s->msp > stack_bottom && s->msp <= stack_top);
    hw_check_u32("interrupts on (PRIMASK = 0), as after a reset", 0u, s->primask);
    hw_check_u32("SysTick was stopped before the jump (CTRL.ENABLE = 0)", 0u,
                 s->systick_ctrl & SysTick_CTRL_ENABLE_Msk);
    hw_check_u32("the header in front of the app has this app's version", APP_VERSION, header_version());
}

static void check_own_interrupt(void)
{
    uint32_t start;

    hw_section("this app's own SysTick interrupt");
    tick_init();
    start = tick_ms();
    cycles_wait(SYSCLK_HZ / 10u);       /* 100 ms by the cycle counter */
    hw_check_range("SysTick_Handler ran about 100 times in 100 ms", 98u, 102u, tick_ms() - start);
}

int main(void)
{
    entry_state_t entry;
    uint32_t half_period;
    uint32_t last;

    /* First thing: nothing below has changed these yet. */
    entry.vtor = SCB->VTOR;
    entry.msp = __get_MSP();
    entry.primask = __get_PRIMASK();
    entry.systick_ctrl = SysTick->CTRL;

    uart_init();
    led_init();
    cycles_init();
    uart_puts("\n######## Project 11 - app ");
    print_version(APP_VERSION);
    uart_puts(", running from slot ");
    uart_putc(slot_name());
    uart_puts("\n");
    print_state(&entry);

    check_handover(&entry);
    check_own_interrupt();
    hw_summary();
    led_set(LED_RED, g_hw_checks_failed != 0);

    /* Blink with the cycle counter, so it blinks even if SysTick doesn't run. */
    half_period = (slot_name() == 'A') ? (SYSCLK_HZ / 2u) : (SYSCLK_HZ / 8u);
    uart_puts("\nBlinking green (slot A: slow, slot B: fast). Press r to reset into the bootloader.\n");
    last = cycles_now();
    for (;;) {
        if (uart_try_getc() == 'r') {
            uart_puts("Reset.\n");
            while ((USART3->ISR & USART_ISR_TC) == 0u) {
            }
            NVIC_SystemReset();
        }
        if ((uint32_t)(cycles_now() - last) >= half_period) {
            last += half_period;
            led_toggle(LED_GREEN);
        }
    }
}
