/*
 * hwcheck.h - PASS/FAIL checks printed over the serial port, like the
 * katas' check.h, but running on the board. Given.
 *
 *     PASS  PC3 is an output
 *     FAIL  PC2 is an output: expected 0x00000001, got 0x00000003
 *
 * Call uart_init() before the first check.
 */
#ifndef HWCHECK_H
#define HWCHECK_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

static int g_hw_checks_run;
static int g_hw_checks_failed;

static inline void hw_section(const char *title)
{
    uart_puts("\n== ");
    uart_puts(title);
    uart_puts("\n");
}

static inline void hw_pass(const char *what)
{
    g_hw_checks_run++;
    uart_puts("  PASS  ");
    uart_puts(what);
    uart_puts("\n");
}

/* Prints "  FAIL  what: " and leaves the line open for the details. */
static inline void hw_fail(const char *what)
{
    g_hw_checks_run++;
    g_hw_checks_failed++;
    uart_puts("  FAIL  ");
    uart_puts(what);
    uart_puts(": ");
}

static inline void hw_check_true(const char *what, bool actual)
{
    if (actual) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts("expected true, got false\n");
    }
}

static inline void hw_check_u32(const char *what, uint32_t expected, uint32_t actual)
{
    if (expected == actual) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts("expected ");
        uart_put_hex32(expected);
        uart_puts(", got ");
        uart_put_hex32(actual);
        uart_puts("\n");
    }
}

/* Decimal, for counts and times. */
static inline void hw_check_dec(const char *what, uint32_t expected, uint32_t actual)
{
    if (expected == actual) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts("expected ");
        uart_put_u32(expected);
        uart_puts(", got ");
        uart_put_u32(actual);
        uart_puts("\n");
    }
}

/* lo <= actual <= hi, decimal. */
static inline void hw_check_range(const char *what, uint32_t lo, uint32_t hi, uint32_t actual)
{
    if (actual >= lo && actual <= hi) {
        hw_pass(what);
    } else {
        hw_fail(what);
        uart_puts("expected ");
        uart_put_u32(lo);
        uart_puts("..");
        uart_put_u32(hi);
        uart_puts(", got ");
        uart_put_u32(actual);
        uart_puts("\n");
    }
}

static inline void hw_summary(void)
{
    uart_puts("\n");
    uart_put_u32((uint32_t)(g_hw_checks_run - g_hw_checks_failed));
    uart_puts(" of ");
    uart_put_u32((uint32_t)g_hw_checks_run);
    if (g_hw_checks_failed == 0) {
        uart_puts(" checks passed - all good.\n");
    } else {
        uart_puts(" checks passed - ");
        uart_put_u32((uint32_t)g_hw_checks_failed);
        uart_puts(" FAILED (scroll up for FAIL lines).\n");
    }
}

#endif /* HWCHECK_H */
