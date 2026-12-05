/*
 * Tests for kata 12, parts 1 and 2. Do not edit; fix exercise.c instead.
 * Built with AddressSanitizer and UBSan, like the other katas.
 */
#define _POSIX_C_SOURCE 200809L

#include <inttypes.h>
#include <stdio.h>
#include <time.h>

#include "check.h"
#include "fake_hw.h"
#include "isr_shared.h"

#define IRQ_PERIOD_US 20u           /* a fake interrupt every 20 us */
#define STRESS_SECONDS 0.5
#define SAMPLE_VALUE 3u             /* fake_hw.c adds 3 on every interrupt */

static double seconds_now(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* ---------------- Part 1 ---------------- */

static void test_take_basic(void)
{
    stats_t out;

    check_section("part 1: stats_take copies and resets (no interrupts running)");
    stats_take(&out);                   /* start from zero */
    stats_isr(5);
    stats_isr(9);
    stats_isr(7);
    stats_take(&out);
    check_int("count after 3 samples", 3, (long)out.count);
    check_int("sum of 5 + 9 + 7", 21, (long)out.sum);
    check_int("max", 9, (long)out.max);
    check_int("g_stats.count reset to 0", 0, (long)g_stats.count);
    check_int("g_stats.sum reset to 0", 0, (long)g_stats.sum);
    check_int("g_stats.max reset to 0", 0, (long)g_stats.max);

    stats_take(&out);
    check_int("a second take with no new samples: count", 0, (long)out.count);
}

static void test_take_nesting(void)
{
    stats_t out;
    uint32_t outer;
    bool on_after;
    bool off_inside;

    check_section("part 1: interrupts are put back the way they were");
    irq_enable();
    stats_take(&out);
    check_true("interrupts were on before -> still on after stats_take", fake_irq_enabled());

    outer = irq_save();                 /* the caller's own critical section */
    stats_take(&out);
    off_inside = !fake_irq_enabled();
    irq_restore(outer);
    on_after = fake_irq_enabled();
    check_true("called with interrupts off (nested) -> still off after stats_take "
               "(irq_enable() at the end would switch them on too early)", off_inside);
    check_true("and the caller's irq_restore switches them back on", on_after);
}

static void test_take_stress(void)
{
    stats_t out;
    uint32_t total_count = 0;
    uint32_t total_sum = 0;
    uint32_t calls;
    long takes = 0;
    long torn = 0;
    double end;

    check_section("part 1: main loop takes while an interrupt fires every 20 us (0.5 s)");
    stats_take(&out);
    fake_irq_start(IRQ_PERIOD_US);
    end = seconds_now() + STRESS_SECONDS;

    while (seconds_now() < end) {
        stats_take(&out);
        takes = takes + 1;
        total_count = total_count + out.count;
        total_sum = total_sum + out.sum;
        /* Every sample is 3, so a snapshot taken in one step has
         * sum == 3 * count, and max == 3 if count > 0, else 0. */
        if (out.sum != SAMPLE_VALUE * out.count
            || out.max != (out.count > 0u ? SAMPLE_VALUE : 0u)) {
            torn = torn + 1;
        }
    }

    fake_irq_stop();
    stats_take(&out);                   /* whatever arrived at the very end */
    total_count = total_count + out.count;
    total_sum = total_sum + out.sum;
    calls = fake_isr_calls();

    printf("  info  %u interrupts, %ld calls to stats_take\n", (unsigned int)calls, takes);
    check_true("the fake interrupt actually ran (more than 100 times)", calls > 100u);
    check_int("snapshots where count, sum and max disagree (an interrupt in the middle of the copy)",
              0, torn);
    check_int("samples lost (interrupt between the copy and the reset)",
              0, (long)calls - (long)total_count);
    check_int("sum collected == sum the ISR added", (long)fake_isr_sum(), (long)total_sum);
    check_true("interrupts on again at the end", fake_irq_enabled());
}

/* ---------------- Part 2 ---------------- */

/* One read with the timer at 'start', moving 'step' per register read.
 * The answer must be a value the counter really had during the call. */
static bool read_ok(uint64_t start, uint32_t step, uint64_t *got, uint64_t *after)
{
    fake_gtimer_set(start, step);
    *got = timer_read64();
    *after = fake_gtimer_now();
    return *got >= start && *got <= *after;
}

static void check_read(const char *what, uint64_t start, uint32_t step)
{
    uint64_t got;
    uint64_t after;

    if (read_ok(start, step, &got, &after)) {
        check_record_pass(what);
    } else {
        check_record_fail(what);
        printf("got 0x%016" PRIX64 ", but the counter only went from 0x%016" PRIX64
               " to 0x%016" PRIX64 " during the call\n", got, start, after);
    }
}

static void test_timer(void)
{
    static const uint32_t steps[] = { 1u, 2u, 7u, 0x100u };
    char name[120];
    uint64_t start;
    uint64_t got;
    uint64_t after;
    uint64_t prev;
    size_t s;
    int i;

    check_section("part 2: timer_read64 (64-bit counter through two 32-bit registers)");
    check_read("timer stopped at 0x00000005_00001000", 0x0000000500001000u, 0u);
    check_read("timer running, no carry near", 0x0000000500001000u, 1u);
    check_read("HI is not just shifted into the low half (cast before shift)",
               0xABCD123400000010u, 1u);

    for (s = 0; s < sizeof(steps) / sizeof(steps[0]); s++) {
        bool all_ok = true;

        for (start = 0x00000001FFFFFE00u; start <= 0x00000001FFFFFFFFu; start++) {
            if (!read_ok(start, steps[s], &got, &after)) {
                all_ok = false;
                break;
            }
        }
        snprintf(name, sizeof(name),
                 "LO wraps during the call: every start 0x1_FFFFFE00..0x1_FFFFFFFF, "
                 "%u tick(s) per read", (unsigned int)steps[s]);
        if (all_ok) {
            check_record_pass(name);
        } else {
            check_record_fail(name);
            printf("start 0x%016" PRIX64 ": got 0x%016" PRIX64 ", the counter went only up to 0x%016"
                   PRIX64 "\n", start, got, after);
        }
    }

    fake_gtimer_set(0x00000000FFFFFF00u, 5u);
    prev = 0;
    for (i = 0; i < 200; i++) {
        got = timer_read64();
        if (got < prev) {
            break;
        }
        prev = got;
        fake_gtimer_set(fake_gtimer_now(), 5u);     /* reset the endless-loop counter */
    }
    check_int("200 reads in a row across the carry never go backwards (reads done)", 200, i);
}

int main(void)
{
    printf("Kata 12 - data shared with an interrupt (parts 1 and 2)\n");
    test_take_basic();
    test_take_nesting();
    test_take_stress();
    test_timer();
    return check_summary();
}
