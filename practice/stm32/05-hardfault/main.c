/*
 * Project 05 - self-checks, then a menu of real crashes. Given: do not
 * change, except to fix the bug in set_name() once gdb has found it.
 */
#include <string.h>

#include "hardfault.h"
#include "hwcheck.h"

#define FN_WINDOW 128u      /* a trigger function is shorter than this */

/* The address of a function's first instruction (bit 0 is the Thumb marker). */
static uint32_t fn_addr(void (*fn)(uint32_t))
{
    return (uint32_t)(uintptr_t)fn & ~1u;
}

static bool in_fn(uint32_t addr, void (*fn)(uint32_t))
{
    return addr >= fn_addr(fn) && addr < fn_addr(fn) + FN_WINDOW;
}

static void check_name(const char *what, uint32_t cfsr, uint32_t hfsr, const char *expected)
{
    fault_info_t info = { 0 };

    info.cfsr = cfsr;
    info.hfsr = hfsr;
    hw_check_true(what, strcmp(fault_name(&info), expected) == 0);
}

static void check_names(void)
{
    hw_section("fault_name: decoding CFSR and HFSR (made-up values, no crash yet)");
    check_name("UNDEFINSTR -> undefined instruction", SCB_CFSR_UNDEFINSTR_Msk, SCB_HFSR_FORCED_Msk,
               FAULT_UNDEFINSTR);
    check_name("DIVBYZERO -> divide by zero", SCB_CFSR_DIVBYZERO_Msk, 0u, FAULT_DIVBYZERO);
    check_name("INVSTATE -> invalid state", SCB_CFSR_INVSTATE_Msk, 0u, FAULT_INVSTATE);
    check_name("UNALIGNED + DIVBYZERO -> divide by zero (first in the list)",
               SCB_CFSR_UNALIGNED_Msk | SCB_CFSR_DIVBYZERO_Msk, 0u, FAULT_DIVBYZERO);
    check_name("PRECISERR + BFARVALID -> precise bus fault",
               SCB_CFSR_PRECISERR_Msk | SCB_CFSR_BFARVALID_Msk, 0u, FAULT_PRECISERR);
    check_name("IMPRECISERR -> imprecise bus fault", SCB_CFSR_IMPRECISERR_Msk, 0u, FAULT_IMPRECISERR);
    check_name("STKERR -> stacking bus fault", SCB_CFSR_STKERR_Msk, 0u, FAULT_STKERR);
    check_name("DACCVIOL + MMARVALID -> MemManage data access",
               SCB_CFSR_DACCVIOL_Msk | SCB_CFSR_MMARVALID_Msk, 0u, FAULT_DACCVIOL);
    check_name("MSTKERR -> MemManage stacking", SCB_CFSR_MSTKERR_Msk, 0u, FAULT_MSTKERR);
    check_name("BFARVALID alone is not a cause -> unknown", SCB_CFSR_BFARVALID_Msk, 0u, FAULT_UNKNOWN);
    check_name("CFSR 0, HFSR VECTTBL -> vector table read", 0u, SCB_HFSR_VECTTBL_Msk, FAULT_VECTTBL);
    check_name("CFSR 0, HFSR FORCED -> unknown", 0u, SCB_HFSR_FORCED_Msk, FAULT_UNKNOWN);
}

static void check_crashes(void)
{
    bool faulted;

    hw_section("real crash 1: udf #0, with r0 = 0xC0DE0001");
    faulted = fault_try(trigger_undefined, 0xC0DE0001u);
    hw_check_true("it faulted, and we came back", faulted);
    hw_check_true("name: undefined instruction", strcmp(fault_name(&g_fault), FAULT_UNDEFINSTR) == 0);
    hw_check_true("CFSR has UNDEFINSTR", (g_fault.cfsr & SCB_CFSR_UNDEFINSTR_Msk) != 0u);
    hw_check_true("HFSR has FORCED (UsageFault is off, so it became a HardFault)",
                  (g_fault.hfsr & SCB_HFSR_FORCED_Msk) != 0u);
    hw_check_u32("pc = the first instruction of trigger_undefined", fn_addr(trigger_undefined), g_fault.pc);
    hw_check_u32("r0 = the marker", 0xC0DE0001u, g_fault.r0);
    hw_check_true("xpsr T bit (24) is 1", (g_fault.xpsr & (1u << 24)) != 0u);
    hw_check_u32("no bus fault address (bfar 0)", 0u, g_fault.bfar);

    hw_section("real crash 2: calling a NULL function pointer");
    faulted = fault_try(trigger_bad_call, 0u);
    hw_check_true("it faulted", faulted);
    hw_check_true("name: invalid state", strcmp(fault_name(&g_fault), FAULT_INVSTATE) == 0);
    hw_check_u32("pc = 0 (where it jumped)", 0u, g_fault.pc);
    hw_check_true("lr points back into trigger_bad_call (the caller!)", in_fn(g_fault.lr & ~1u, trigger_bad_call));
    hw_check_true("xpsr T bit is 0 (address 0 is even: 'not Thumb')", (g_fault.xpsr & (1u << 24)) == 0u);

    hw_section("real crash 3: 7 / 0");
    faulted = fault_try(trigger_divide, 7u);
    hw_check_true("it faulted", faulted);
    hw_check_true("name: divide by zero", strcmp(fault_name(&g_fault), FAULT_DIVBYZERO) == 0);
    hw_check_true("pc is inside trigger_divide", in_fn(g_fault.pc, trigger_divide));

    hw_section("real crash 4: a 32-bit read from an odd address");
    faulted = fault_try(trigger_unaligned, 0u);
    hw_check_true("it faulted", faulted);
    hw_check_true("name: unaligned access", strcmp(fault_name(&g_fault), FAULT_UNALIGNED) == 0);
    hw_check_true("pc is inside trigger_unaligned", in_fn(g_fault.pc, trigger_unaligned));
}

/* ---------------- a bug to find with a gdb watchpoint ---------------- */

typedef struct {
    char name[8];
    uint32_t speed;
} settings_t;

settings_t g_settings = { "pump", 1500u };

/* Planted bug: find it with gdb (README), then fix it here. */
__attribute__((noinline)) static void set_name(const char *name)
{
    char *dst = (char *)&g_settings;     /* name is the first field */
    size_t i;

    for (i = 0; i <= strlen(name) && i <= sizeof g_settings.name; i++) {
        dst[i] = name[i];
    }
}

static void settings_demo(void)
{
    uart_puts("  speed before: ");
    uart_put_u32(g_settings.speed);
    set_name("motor-01");
    uart_puts(", name now \"");
    uart_puts(g_settings.name);
    uart_puts("\", speed after: ");
    uart_put_u32(g_settings.speed);
    uart_puts("\n  Nobody wrote to speed... or did they? (README: gdb watchpoint)\n");
}

/* Address 0 on this chip is ITCM RAM, not "nothing": a NULL write works. */
static void null_write_demo(void)
{
    uint32_t *volatile null_pointer = 0;

    *null_pointer = 0xDEADBEEFu;
    uart_puts("  wrote 0xDEADBEEF to address 0, reading it back: ");
    uart_put_hex32(*null_pointer);
    uart_puts("\n  No fault! Only the MPU can make address 0 fault (README).\n");
}

static void menu(void)
{
    uart_puts("\nPress a key in picocom. 1-4 crash for real (press RESET to start again):\n"
              "  1  undefined instruction     2  call a NULL function pointer\n"
              "  3  divide by zero            4  unaligned read\n"
              "  5  the settings bug (for a gdb watchpoint)\n"
              "  6  write to a NULL pointer\n");
}

int main(void)
{
    uart_init();
    led_init();
    fault_traps_init();
    uart_puts("\n\n######## Project 05 - HardFault\n");

    check_names();
    check_crashes();
    hw_summary();

    led_set(LED_GREEN, g_hw_checks_failed == 0);
    menu();
    for (;;) {
        switch (uart_try_getc()) {
        case '1':
            trigger_undefined(0x11111111u);
            break;
        case '2':
            trigger_bad_call(0x22222222u);
            break;
        case '3':
            trigger_divide(3u);
            break;
        case '4':
            trigger_unaligned(0x44444444u);
            break;
        case '5':
            settings_demo();
            break;
        case '6':
            null_write_demo();
            break;
        case -1:
        default:
            break;
        }
    }
}
