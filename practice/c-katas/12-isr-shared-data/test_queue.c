/*
 * Tests for kata 12, part 3 (the lock-free queue). Do not edit; fix
 * exercise.c instead.
 *
 * Built with ThreadSanitizer (TSan). TSan watches every memory access of
 * the two threads and reports a "data race" when one thread writes memory
 * that the other reads, with nothing that orders the two (no lock, no
 * release/acquire pair). On a PC the wrong order often gives the right
 * answer by luck; TSan reports it anyway.
 */
#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <time.h>

#include "check.h"
#include "isr_shared.h"

#define STRESS_ITEMS 200000u
#define STRESS_TIMEOUT_S 20.0

/* Stop at the first race report instead of printing hundreds. */
const char *__tsan_default_options(void);
const char *__tsan_default_options(void)
{
    return "halt_on_error=1";
}

static spsc_t g_queue;
static atomic_bool g_give_up;

static double seconds_now(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void test_single_thread(void)
{
    spsc_t q;
    uint32_t out;
    uint32_t i;
    uint32_t round;
    bool ok;

    check_section("part 3: one thread: empty, full, order");
    spsc_init(&q);
    out = 0xDEADBEEFu;
    check_false("spsc_get on a new queue", spsc_get(&q, &out));
    check_u32("*out left alone when empty", 0xDEADBEEFu, out);

    ok = true;
    for (i = 0; i < SPSC_CAPACITY; i++) {
        ok = ok && spsc_put(&q, 100u + i);
    }
    check_true("15 puts into 16 slots all succeed", ok);
    check_false("the 16th put fails (full)", spsc_put(&q, 999u));

    ok = true;
    for (i = 0; i < SPSC_CAPACITY; i++) {
        ok = ok && spsc_get(&q, &out) && out == 100u + i;
    }
    check_true("15 gets return 100..114 in order", ok);
    check_false("then empty again", spsc_get(&q, &out));

    ok = true;
    for (round = 0; round < 50u && ok; round++) {
        for (i = 0; i < 5u; i++) {
            ok = ok && spsc_put(&q, round * 10u + i);
        }
        for (i = 0; i < 5u; i++) {
            ok = ok && spsc_get(&q, &out) && out == round * 10u + i;
        }
    }
    check_true("50 rounds of 5 puts + 5 gets (the indices wrap ~15 times)", ok);
}

static void *producer(void *arg)
{
    uint32_t i = 0;

    (void)arg;
    while (i < STRESS_ITEMS && !atomic_load(&g_give_up)) {
        if (spsc_put(&g_queue, i)) {
            i = i + 1u;
        } else {
            sched_yield();          /* full: let the consumer run */
        }
    }
    return NULL;
}

static void test_two_threads(void)
{
    pthread_t thread;
    uint32_t expected = 0;
    uint32_t got = 0;
    uint32_t first_bad = 0;
    bool bad = false;
    double end;

    check_section("part 3: two threads, 200000 values through the queue");
    printf("  info  a ThreadSanitizer 'data race' report below means a missing or\n"
           "        wrong memory order: see README.md, 'Reading a TSan report'.\n");
    fflush(stdout);

    spsc_init(&g_queue);
    atomic_store(&g_give_up, false);
    pthread_create(&thread, NULL, producer, NULL);

    end = seconds_now() + STRESS_TIMEOUT_S;
    while (expected < STRESS_ITEMS) {
        if (spsc_get(&g_queue, &got)) {
            if (got != expected && !bad) {
                bad = true;
                first_bad = expected;
                break;
            }
            expected = expected + 1u;
        } else if (seconds_now() > end) {
            break;
        } else {
            sched_yield();          /* empty: let the producer run */
        }
    }
    atomic_store(&g_give_up, true);
    pthread_join(thread, NULL);

    if (bad) {
        check_record_fail("values arrive in order, none lost or repeated");
        printf("expected %u, got %u\n", (unsigned int)first_bad, (unsigned int)got);
    } else {
        check_record_pass("values arrive in order, none lost or repeated");
    }
    check_int("values received", (long)STRESS_ITEMS, (long)expected);
}

int main(void)
{
    printf("Kata 12 - data shared with an interrupt (part 3: lock-free queue)\n");
    test_single_thread();
    if (g_checks_failed == 0) {
        test_two_threads();
    } else {
        printf("\n  (two-thread test skipped: make the one-thread checks pass first)\n");
    }
    return check_summary();
}
