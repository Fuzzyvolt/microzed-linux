/*
 * reset_checks.h - project 09: the reset-cause checks, shared by main.c
 * (on the board) and host_test.c (on the laptop). Given.
 *
 * Each line is the RCC->RSR value one kind of reset leaves behind
 * (RM0468, "Reset source identification"), and the answer expected.
 * Include hwcheck.h (board) or host_test.c's stand-ins first.
 */
#ifndef RESET_CHECKS_H
#define RESET_CHECKS_H

#include "flash_wdg.h"

static const char *reset_cause_name(reset_cause_t cause)
{
    switch (cause) {
    case RESET_POWER_ON:  return "power-on";
    case RESET_BROWNOUT:  return "brown-out";
    case RESET_PIN:       return "NRST pin (RESET button, or the debugger)";
    case RESET_SOFTWARE:  return "software (NVIC_SystemReset)";
    case RESET_IWDG:      return "independent watchdog (IWDG)";
    case RESET_WWDG:      return "window watchdog (WWDG)";
    case RESET_LOW_POWER: return "illegal low-power entry";
    case RESET_UNKNOWN:   return "unknown";
    default:              return "(not a reset_cause_t)";
    }
}

#define RSR_CPU   RCC_RSR_CPURSTF
#define RSR_PIN   RCC_RSR_PINRSTF

typedef struct {
    const char *what;
    uint32_t rsr;
    reset_cause_t expected;
} reset_case_t;

static const reset_case_t k_reset_cases[] = {
    { "power-on: POR + BOR + PIN + D1 + D2 + CPU",
      RCC_RSR_PORRSTF | RCC_RSR_BORRSTF | RSR_PIN | RCC_RSR_D1RSTF | RCC_RSR_D2RSTF | RSR_CPU, RESET_POWER_ON },
    { "RESET button: PIN + CPU", RSR_PIN | RSR_CPU, RESET_PIN },
    { "brown-out: BOR + PIN + CPU", RCC_RSR_BORRSTF | RSR_PIN | RSR_CPU, RESET_BROWNOUT },
    { "NVIC_SystemReset: SFT + PIN + CPU", RCC_RSR_SFTRSTF | RSR_PIN | RSR_CPU, RESET_SOFTWARE },
    { "IWDG: IWDG1 + PIN + CPU", RCC_RSR_IWDG1RSTF | RSR_PIN | RSR_CPU, RESET_IWDG },
    { "WWDG: WWDG1 + PIN + CPU", RCC_RSR_WWDG1RSTF | RSR_PIN | RSR_CPU, RESET_WWDG },
    { "illegal Stop entry: LPWR + PIN + CPU", RCC_RSR_LPWRRSTF | RSR_PIN | RSR_CPU, RESET_LOW_POWER },
    { "no flags at all", 0u, RESET_UNKNOWN },
    { "CPU flag only", RSR_CPU, RESET_UNKNOWN },
};

static void check_reset_decoding(void)
{
    uint32_t i;

    hw_section("part 1: reset_cause_decode, one line per kind of reset");
    for (i = 0; i < sizeof(k_reset_cases) / sizeof(k_reset_cases[0]); i++) {
        reset_cause_t got = reset_cause_decode(k_reset_cases[i].rsr);

        if (got == k_reset_cases[i].expected) {
            hw_pass(k_reset_cases[i].what);
        } else {
            hw_fail(k_reset_cases[i].what);
            uart_puts("expected ");
            uart_puts(reset_cause_name(k_reset_cases[i].expected));
            uart_puts(", got ");
            uart_puts(reset_cause_name(got));
            uart_puts("\n");
        }
    }
}

#endif /* RESET_CHECKS_H */
