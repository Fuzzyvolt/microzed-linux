/*
 * Project 04 - self-checks and measurements. Given: do not change.
 */
#include "cycles.h"
#include "hwcheck.h"
#include "isr_shared.h"

#define RUN_MS 1000u

typedef struct {
    uint32_t lost;          /* samples the ISR added but no snapshot contained */
    uint32_t torn;          /* snapshots where count, sum and max disagree */
    uint32_t samples;       /* samples the ISR added during the run */
} stress_result_t;

/* Take snapshots as fast as possible for RUN_MS, with the given function. */
static stress_result_t stress(void (*take)(stats_t *))
{
    stress_result_t r = { 0, 0, 0 };
    stats_t out;
    uint32_t total = 0;
    uint32_t calls_before;
    uint32_t calls_after;
    uint32_t start;

    __disable_irq();
    take(&out);                                 /* start from zero */
    calls_before = isr_calls();
    __enable_irq();

    start = tick_ms();
    while ((uint32_t)(tick_ms() - start) < RUN_MS) {
        take(&out);
        total += out.count;
        if (out.sum != SAMPLE_VALUE * out.count || out.max != (out.count > 0u ? SAMPLE_VALUE : 0u)) {
            r.torn++;
        }
    }

    __disable_irq();                            /* the last samples, with the ISR held off */
    take(&out);
    total += out.count;
    calls_after = isr_calls();
    __enable_irq();

    r.samples = calls_after - calls_before;
    r.lost = r.samples - total;
    return r;
}

static void print_result(const char *name, stress_result_t r)
{
    uart_puts("  info  ");
    uart_puts(name);
    uart_puts(": ");
    uart_put_u32(r.samples);
    uart_puts(" samples, ");
    uart_put_u32(r.lost);
    uart_puts(" lost, ");
    uart_put_u32(r.torn);
    uart_puts(" torn snapshots\n");
}

static void check_part1(void)
{
    stats_t out;
    stress_result_t mine;
    stress_result_t unprotected;
    uint32_t primask_after;

    hw_section("part 1: PRIMASK is put back the way it was");
    stats_take(&out);
    hw_check_dec("interrupts on before -> on after (PRIMASK 0)", 0u, __get_PRIMASK());
    __disable_irq();
    stats_take(&out);
    primask_after = __get_PRIMASK();
    __enable_irq();
    hw_check_dec("interrupts off before (nested) -> still off after (PRIMASK 1)", 1u, primask_after);

    hw_section("part 1: 20 000 interrupts a second, snapshots as fast as possible (1 s each)");
    unprotected = stress(stats_take_unprotected);
    print_result("without a critical section", unprotected);
    mine = stress(stats_take);
    print_result("your stats_take          ", mine);
    hw_check_range("the interrupt ran (about 20 000 samples in 1 s)", 19000u, 21000u, mine.samples);
    hw_check_dec("no samples lost", 0u, mine.lost);
    hw_check_dec("no torn snapshots", 0u, mine.torn);
}

typedef struct {
    uint32_t backwards;     /* readings smaller than the one before */
    uint32_t reads;
} clock_result_t;

static clock_result_t clock_run(uint64_t (*read)(void))
{
    clock_result_t r = { 0, 0 };
    uint64_t prev = read();
    uint32_t start = tick_ms();

    while ((uint32_t)(tick_ms() - start) < RUN_MS) {
        uint64_t now = read();

        if (now < prev) {
            r.backwards++;
        }
        prev = now;
        r.reads++;
    }
    return r;
}

static void print_clock(const char *name, clock_result_t r)
{
    uart_puts("  info  ");
    uart_puts(name);
    uart_puts(": ");
    uart_put_u32(r.reads);
    uart_puts(" reads, went backwards ");
    uart_put_u32(r.backwards);
    uart_puts(" times\n");
}

static void check_part2(void)
{
    uint64_t t0;
    uint64_t t1;
    uint32_t wraps0;
    clock_result_t naive;
    clock_result_t hilohi;
    clock_result_t mine;

    hw_section("part 2: time64_us, 1 MHz with a 16-bit counter (wraps every 65.536 ms)");
    t0 = time64_us();
    cycles_wait(SYSCLK_HZ);                     /* exactly 1 s of CPU cycles */
    t1 = time64_us();
    hw_check_true("time goes forward", t1 > t0);
    hw_check_range("1 s of CPU cycles = 1 000 000 us (+-100)", 999900u, 1000100u, (uint32_t)(t1 - t0));

    naive = clock_run(time64_naive);
    print_clock("naive (wraps, CNT)        ", naive);
    hilohi = clock_run(time64_hilohi);
    print_clock("kata 12 (wraps, CNT, wraps)", hilohi);
    wraps0 = g_tim2_wraps;
    mine = clock_run(time64_us);
    print_clock("your time64_us            ", mine);
    hw_check_range("the counter wrapped about 15 times during your run", 14u, 16u, g_tim2_wraps - wraps0);
    hw_check_dec("your time64_us never went backwards", 0u, mine.backwards);
}

int main(void)
{
    stats_t out;
    uint32_t next_ms;

    uart_init();
    led_init();
    tick_init();
    cycles_init();
    timers_init();
    uart_puts("\n\n######## Project 04 - data shared with an interrupt\n");

    check_part1();
    check_part2();
    hw_summary();

    uart_puts("\nEvery second: the time, and the samples collected in that second.\n");
    led_set(LED_RED, g_hw_checks_failed != 0);
    stats_take(&out);
    next_ms = tick_ms() + 1000u;
    for (;;) {
        if ((int32_t)(tick_ms() - next_ms) >= 0) {
            next_ms += 1000u;
            stats_take(&out);
            uart_puts("t = ");
            uart_put_u32((uint32_t)(time64_us() / 1000u));
            uart_puts(" ms, samples: ");
            uart_put_u32(out.count);
            uart_puts("\n");
            led_toggle(LED_GREEN);
        }
    }
}
