/*
 * Tests for kata 17 - interrupt priorities. Do not edit; fix exercise.c instead.
 */
#include <stdio.h>

#include "check.h"
#include "irq_priority.h"

static void test_prio_to_reg(void)
{
    check_section("prio_to_reg: the byte that the chip stores");
    check_u8("0", 0x00, prio_to_reg(0));
    check_u8("1", 0x10, prio_to_reg(1));
    check_u8("5", 0x50, prio_to_reg(5));
    check_u8("15, the least urgent", 0xF0, prio_to_reg(15));
    check_u8("16 doesn't fit: store 15, not 0", 0xF0, prio_to_reg(16));
    check_u8("255 doesn't fit either", 0xF0, prio_to_reg(255));
}

static void test_may_use_rtos(void)
{
    check_section("may_use_rtos: which handlers may call FreeRTOS");
    check_false("0, the value after a reset", may_use_rtos(0));
    check_false("4, just too urgent", may_use_rtos(4));
    check_true("5, exactly the limit", may_use_rtos(5));
    check_true("6", may_use_rtos(6));
    check_true("15", may_use_rtos(15));
}

static void test_can_run(void)
{
    check_section("can_run: main or a task is running, no limit");
    check_true("priority 0", can_run(0, NOBODY, 0));
    check_true("priority 15 is still more urgent than main", can_run(15, NOBODY, 0));

    check_section("can_run: a handler with priority 6 is running");
    check_true("1 cuts in", can_run(1, 6, 0));
    check_true("5 cuts in", can_run(5, 6, 0));
    check_false("6 waits: the same isn't enough", can_run(6, 6, 0));
    check_false("9 waits", can_run(9, 6, 0));

    check_section("can_run: BASEPRI is 0x50");
    check_true("0 doesn't care", can_run(0, NOBODY, 0x50));
    check_true("4 doesn't care", can_run(4, NOBODY, 0x50));
    check_false("5 waits", can_run(5, NOBODY, 0x50));
    check_false("15 waits", can_run(15, NOBODY, 0x50));
    check_false("4 waits for a handler with 2, whatever BASEPRI says", can_run(4, 2, 0x50));
    check_true("9 runs when BASEPRI is 0xA0", can_run(9, NOBODY, 0xA0));
}

static void test_next_irq(void)
{
    /*                name     prio  enabled pending rtos */
    irq_t irqs[] = { { "uart",  6, true,  false, true  },
                     { "adc",   6, true,  false, true  },
                     { "brake", 1, true,  false, false },
                     { "motor", 0, false, false, false } };

    check_section("next_irq: which one does the chip start?");
    check_int("nothing is pending", -1, next_irq(irqs, 4, NOBODY, 0));

    irqs[3].pending = true;
    check_int("motor is pending but not enabled", -1, next_irq(irqs, 4, NOBODY, 0));

    irqs[1].pending = true;
    check_int("adc", 1, next_irq(irqs, 4, NOBODY, 0));

    irqs[0].pending = true;
    check_int("uart and adc have the same priority: the lower index", 0, next_irq(irqs, 4, NOBODY, 0));

    irqs[2].pending = true;
    check_int("brake is the most urgent", 2, next_irq(irqs, 4, NOBODY, 0));
    check_int("brake cuts in on a handler with 6", 2, next_irq(irqs, 4, 6, 0));
    check_int("brake doesn't care about BASEPRI 0x50", 2, next_irq(irqs, 4, NOBODY, 0x50));

    irqs[2].pending = false;
    check_int("the others wait for a handler with 6", -1, next_irq(irqs, 4, 6, 0));
    check_int("the others wait for BASEPRI 0x50", -1, next_irq(irqs, 4, NOBODY, 0x50));
    check_int("an empty list", -1, next_irq(irqs, 0, NOBODY, 0));
}

static void test_find_wrong_irq(void)
{
    irq_t irqs[] = { { "brake", 1, true,  false, false },
                     { "spare", 0, false, false, true  },
                     { "uart",  5, true,  false, true  },
                     { "adc",   9, true,  false, true  } };

    check_section("find_wrong_irq: a check at the start of the program");
    check_int("all is well", -1, find_wrong_irq(irqs, 4));

    irqs[3].prio = 4;
    check_int("adc calls FreeRTOS with priority 4", 3, find_wrong_irq(irqs, 4));

    irqs[2].prio = 0;
    check_int("uart was forgotten too, and comes first", 2, find_wrong_irq(irqs, 4));

    irqs[1].enabled = true;
    check_int("now spare is switched on", 1, find_wrong_irq(irqs, 4));
    check_int("an empty list", -1, find_wrong_irq(irqs, 0));
}

int main(void)
{
    printf("Kata 17 - interrupt priorities\n");
    test_prio_to_reg();
    test_may_use_rtos();
    test_can_run();
    test_next_irq();
    test_find_wrong_irq();
    return check_summary();
}
