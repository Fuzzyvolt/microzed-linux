/*
 * Project 06 - self-checks, then a stack you can push around from picocom.
 * Given: do not change.
 */
#include "hwcheck.h"
#include "memory.h"

#define STACK_BYTES ((uint32_t)((uintptr_t)&_estack - (uintptr_t)&_sstack))
#define DIG_CHUNK   1000u

int main(void);

/* Objects for where_is(). Where does each one live? Guess before you run. */
static const uint32_t k_table[4] = { 1, 2, 3, 4 };
uint32_t g_counter = 5;
uint32_t g_zeroed;
uint32_t g_explicit_zero = 0;

/* Recursion that uses about 1 KB of stack per level. */
__attribute__((noinline)) static uint32_t dig(uint32_t kb)
{
    volatile uint8_t chunk[DIG_CHUNK];
    uint32_t i;

    for (i = 0; i < DIG_CHUNK; i++) {   /* use all of it, like a real buffer */
        chunk[i] = (uint8_t)kb;
    }
    if (kb > 1u) {
        chunk[DIG_CHUNK - 1u] = (uint8_t)dig(kb - 1u);
    }
    return (uint32_t)chunk[0] + (uint32_t)chunk[DIG_CHUNK - 1u];
}

static void print_range(const char *name, const void *start, const void *end)
{
    uart_puts("  ");
    uart_puts(name);
    uart_put_hex32((uint32_t)(uintptr_t)start);
    uart_puts(" .. ");
    uart_put_hex32((uint32_t)(uintptr_t)end);
    uart_puts("  ");
    uart_put_u32((uint32_t)((uintptr_t)end - (uintptr_t)start));
    uart_puts(" bytes\n");
}

static void print_map(void)
{
    const uint8_t *flash_used_end = (const uint8_t *)&_sidata
                                    + ((uintptr_t)&_edata - (uintptr_t)&_sdata);

    uart_puts("Memory map (from the linker symbols):\n");
    print_range("flash used     ", &_sflash, flash_used_end);
    print_range(".data          ", &_sdata, &_edata);
    print_range(".bss           ", &_sbss, &_ebss);
    print_range("free           ", &_ebss, &_sstack);
    print_range("stack          ", &_sstack, &_estack);
}

static void check_region(const char *what, region_t expected, const void *p)
{
    hw_check_dec(what, (uint32_t)expected, (uint32_t)where_is(p));
}

static void check_part1(void)
{
    static uint32_t s_calls = 1;
    uint32_t local = 0;

    hw_section("part 1: where_is (0 FLASH, 1 DATA, 2 BSS, 3 STACK, 4 OTHER)");
    check_region("a const array", REGION_FLASH, k_table);
    check_region("a string literal", REGION_FLASH, "hello");
    check_region("the code of main()", REGION_FLASH, (const void *)(uintptr_t)main);
    check_region("a global = 5", REGION_DATA, &g_counter);
    check_region("a static local = 1", REGION_DATA, &s_calls);
    check_region("a global with no value", REGION_BSS, &g_zeroed);
    check_region("a global = 0 (!)", REGION_BSS, &g_explicit_zero);
    check_region("a local variable", REGION_STACK, &local);
    check_region("_sstack, the first stack byte", REGION_STACK, &_sstack);
    check_region("_estack, one past the stack", REGION_OTHER, &_estack);
    check_region("the free gap after .bss", REGION_OTHER, &_ebss);
    check_region("SCB (a peripheral)", REGION_OTHER, SCB);
}

static uint32_t used_bytes(void)
{
    return STACK_BYTES - stack_unused_bytes();
}

static void check_part2(void)
{
    uint32_t used_before;
    uint32_t used_after;

    hw_section("part 2: stack painting");
    stack_paint();
    hw_check_u32("the bottom word holds the pattern", STACK_PAINT, (&_sstack)[0]);
    used_before = used_bytes();
    hw_check_range("used so far: main() and the checks, under 1 KB", 1u, 1023u, used_before);
    hw_check_true("the guard zone is intact", stack_guard_ok());

    (void)dig(3);
    used_after = used_bytes();
    hw_check_range("3 levels of dig() use 2.8..3.3 KB more", 2800u, 3300u, used_after - used_before);
    hw_check_true("the guard zone is still intact", stack_guard_ok());

    (void)dig(9);
    hw_check_range("9 KB of dig() in an 8 KB stack: (almost) nothing left unused", 0u, 15u,
                   stack_unused_bytes());
    hw_check_true("... and the guard zone is gone", !stack_guard_ok());
    stack_paint();
}

static void report(void)
{
    uart_puts("  stack used: ");
    uart_put_u32(used_bytes());
    uart_puts(" of ");
    uart_put_u32(STACK_BYTES);
    uart_puts(" bytes");
    if (!stack_guard_ok()) {
        uart_puts("   GUARD ZONE HIT: overflow!");
    }
    uart_puts("\n");
}

int main(void)
{
    uart_init();
    led_init();
    uart_puts("\n\n######## Project 06 - memory and the stack\n");

    print_map();
    check_part1();
    check_part2();
    hw_summary();

    led_set(LED_GREEN, g_hw_checks_failed == 0);
    uart_puts("\nPress 1-9 in picocom to recurse that many KB deep, p to paint again.\n");
    report();
    for (;;) {
        int c = uart_try_getc();

        if (c >= '1' && c <= '9') {
            (void)dig((uint32_t)(c - '0'));
            report();
            led_set(LED_RED, !stack_guard_ok());
        } else if (c == 'p') {
            stack_paint();
            led_set(LED_RED, false);
            report();
        }
    }
}
