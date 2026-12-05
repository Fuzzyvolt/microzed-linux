/*
 * check.h - a tiny test helper for the C katas (no framework to install).
 *
 * Each check prints one line:
 *     PASS  rb_get after wrap
 *     FAIL  rb_get after wrap: expected 0x42, got 0x00
 *
 * At the end, check_summary() prints the totals and returns the exit code
 * for main(): 0 if everything passed, 1 otherwise.
 *
 * Everything is "static inline" so each test program gets its own copy and
 * the compiler does not warn about helpers a test does not use.
 */
#ifndef CHECK_H
#define CHECK_H

#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Counters shared by all the check functions in one test program. */
static int g_checks_run = 0;
static int g_checks_failed = 0;

/* Record one result and print the PASS line. Used by every check below. */
static inline void check_record_pass(const char *what)
{
    g_checks_run = g_checks_run + 1;
    printf("  PASS  %s\n", what);
}

/* Record one failure. The caller prints the details after "FAIL  what: ". */
static inline void check_record_fail(const char *what)
{
    g_checks_run = g_checks_run + 1;
    g_checks_failed = g_checks_failed + 1;
    printf("  FAIL  %s: ", what);
}

/*
 * Print a heading before a group of checks. fflush() makes sure the text is
 * on screen even if the code under test crashes right after (for example a
 * size_t underflow that reads far past the end of a buffer).
 */
static inline void check_section(const char *title)
{
    printf("\n== %s\n", title);
    fflush(stdout);
}

static inline void check_true(const char *what, bool actual)
{
    if (actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected true, got false\n");
    }
}

static inline void check_false(const char *what, bool actual)
{
    if (!actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected false, got true\n");
    }
}

static inline void check_u8(const char *what, uint8_t expected, uint8_t actual)
{
    if (expected == actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected 0x%02X, got 0x%02X\n", (unsigned int)expected, (unsigned int)actual);
    }
}

static inline void check_u16(const char *what, uint16_t expected, uint16_t actual)
{
    if (expected == actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected 0x%04X, got 0x%04X\n", (unsigned int)expected, (unsigned int)actual);
    }
}

static inline void check_u32(const char *what, uint32_t expected, uint32_t actual)
{
    if (expected == actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected 0x%08" PRIX32 ", got 0x%08" PRIX32 "\n", expected, actual);
    }
}

/* Plain decimal numbers: counts, sizes, state numbers. */
static inline void check_int(const char *what, long expected, long actual)
{
    if (expected == actual) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("expected %ld, got %ld\n", expected, actual);
    }
}

/* Compare two byte arrays and report the first byte that differs. */
static inline void check_bytes(const char *what, const uint8_t *expected,
                               const uint8_t *actual, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        if (expected[i] != actual[i]) {
            check_record_fail(what);
            printf("byte [%zu]: expected 0x%02X, got 0x%02X\n",
                   i, (unsigned int)expected[i], (unsigned int)actual[i]);
            return;
        }
    }
    check_record_pass(what);
}

/* Print the totals. Return value goes straight out of main(). */
static inline int check_summary(void)
{
    int passed = g_checks_run - g_checks_failed;

    printf("\n%d of %d checks passed", passed, g_checks_run);
    if (g_checks_failed == 0) {
        printf(" - all good.\n");
        return 0;
    }
    printf(" - %d FAILED (scroll up for FAIL lines).\n", g_checks_failed);
    return 1;
}

#endif /* CHECK_H */
