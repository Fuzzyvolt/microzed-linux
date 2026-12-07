/*
 * host_test.c - project 09: run the reset-cause checks on the laptop. Given.
 *
 *     make host            your exercise.c
 *     make host-solution   the model solution
 *
 * Builds with the laptop's gcc and -DHOST_TEST, so exercise.c's register
 * half is left out. The functions below print like hwcheck.h does on the
 * board, so reset_checks.h runs unchanged in both places.
 */
#include <stdio.h>

#include "flash_wdg.h"

static int g_hw_checks_run;
static int g_hw_checks_failed;

static inline void uart_puts(const char *text)
{
    fputs(text, stdout);
}

static inline void hw_section(const char *title)
{
    printf("\n== %s\n", title);
    fflush(stdout);
}

static inline void hw_pass(const char *what)
{
    g_hw_checks_run++;
    printf("  PASS  %s\n", what);
}

static inline void hw_fail(const char *what)
{
    g_hw_checks_run++;
    g_hw_checks_failed++;
    printf("  FAIL  %s: ", what);
}

#include "reset_checks.h"

int main(void)
{
    printf("######## Project 09 - the reset cause, on the laptop\n");
    check_reset_decoding();

    printf("\n%d of %d checks passed", g_hw_checks_run - g_hw_checks_failed, g_hw_checks_run);
    if (g_hw_checks_failed == 0) {
        printf(" - all good.\n");
        return 0;
    }
    printf(" - %d FAILED (scroll up for FAIL lines).\n", g_hw_checks_failed);
    return 1;
}
