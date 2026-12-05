/*
 * fake_hw.c - fake interrupt control and 64-bit timer for kata 12.
 * Given: do not change.
 */
#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include "fake_hw.h"
#include "isr_shared.h"

#define SAMPLE_VALUE  3u    /* every fake interrupt adds the sample 3 */
#define MAX_REG_READS 1000  /* more timer reads than this in one test = endless loop */

stats_t g_stats;

static volatile uint32_t g_isr_calls = 0;
static volatile uint32_t g_isr_sum = 0;

static uint64_t g_timer = 0;
static uint32_t g_timer_step = 0;
static int g_timer_reads = 0;

/* ---------------- interrupts ---------------- */

static void alarm_set(sigset_t *set)
{
    sigemptyset(set);
    sigaddset(set, SIGALRM);
}

uint32_t irq_save(void)
{
    sigset_t alarm;
    sigset_t old;

    alarm_set(&alarm);
    sigprocmask(SIG_BLOCK, &alarm, &old);
    if (sigismember(&old, SIGALRM)) {
        return 0;   /* they were already off */
    }
    return 1;
}

void irq_restore(uint32_t state)
{
    sigset_t alarm;

    if (state != 0) {
        alarm_set(&alarm);
        sigprocmask(SIG_UNBLOCK, &alarm, NULL);
    }
}

void irq_disable(void)
{
    sigset_t alarm;

    alarm_set(&alarm);
    sigprocmask(SIG_BLOCK, &alarm, NULL);
}

void irq_enable(void)
{
    sigset_t alarm;

    alarm_set(&alarm);
    sigprocmask(SIG_UNBLOCK, &alarm, NULL);
}

bool fake_irq_enabled(void)
{
    sigset_t current;

    sigprocmask(SIG_BLOCK, NULL, &current);
    return !sigismember(&current, SIGALRM);
}

void stats_isr(uint32_t sample)
{
    g_stats.count = g_stats.count + 1u;
    g_stats.sum = g_stats.sum + sample;
    if (sample > g_stats.max) {
        g_stats.max = sample;
    }
}

static void on_alarm(int sig)
{
    (void)sig;
    stats_isr(SAMPLE_VALUE);
    g_isr_calls = g_isr_calls + 1u;
    g_isr_sum = g_isr_sum + SAMPLE_VALUE;
}

void fake_irq_start(unsigned int period_us)
{
    struct sigaction sa;
    struct itimerval timer;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_alarm;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGALRM, &sa, NULL);

    g_isr_calls = 0;
    g_isr_sum = 0;
    memset((void *)&g_stats, 0, sizeof(g_stats));

    memset(&timer, 0, sizeof(timer));
    timer.it_interval.tv_usec = (suseconds_t)period_us;
    timer.it_value.tv_usec = (suseconds_t)period_us;
    setitimer(ITIMER_REAL, &timer, NULL);
}

void fake_irq_stop(void)
{
    struct itimerval off;
    uint32_t state;

    /* Block, stop the timer, then unblock: a signal still pending runs now,
     * so it is counted before the test compares the totals. */
    state = irq_save();
    memset(&off, 0, sizeof(off));
    setitimer(ITIMER_REAL, &off, NULL);
    irq_restore(state);
    irq_enable();
}

uint32_t fake_isr_calls(void)
{
    return g_isr_calls;
}

uint32_t fake_isr_sum(void)
{
    return g_isr_sum;
}

/* ---------------- 64-bit timer ---------------- */

static void count_read(void)
{
    g_timer_reads = g_timer_reads + 1;
    if (g_timer_reads > MAX_REG_READS) {
        printf("\n  FAIL  more than %d timer register reads in one call: "
               "an endless retry loop?\n", MAX_REG_READS);
        exit(1);
    }
}

uint32_t gtimer_read_lo(void)
{
    uint32_t lo = (uint32_t)(g_timer & 0xFFFFFFFFu);

    count_read();
    g_timer = g_timer + g_timer_step;
    return lo;
}

uint32_t gtimer_read_hi(void)
{
    uint32_t hi = (uint32_t)(g_timer >> 32);

    count_read();
    g_timer = g_timer + g_timer_step;
    return hi;
}

void fake_gtimer_set(uint64_t value, uint32_t step)
{
    g_timer = value;
    g_timer_step = step;
    g_timer_reads = 0;
}

uint64_t fake_gtimer_now(void)
{
    return g_timer;
}
