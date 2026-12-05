/*
 * Kata 12 - model solution. Compare with your exercise.c after you finish.
 */
#include "fake_hw.h"
#include "isr_shared.h"

/* ---------------- Part 1: critical section ---------------- */

void stats_take(stats_t *out)
{
    uint32_t state = irq_save();

    out->count = g_stats.count;
    out->sum = g_stats.sum;
    out->max = g_stats.max;
    g_stats.count = 0;
    g_stats.sum = 0;
    g_stats.max = 0;

    irq_restore(state);
}

/* ---------------- Part 2: hi, lo, hi again ---------------- */

uint64_t timer_read64(void)
{
    uint32_t hi;
    uint32_t lo;
    uint32_t hi2;

    do {
        hi = gtimer_read_hi();
        lo = gtimer_read_lo();
        hi2 = gtimer_read_hi();
    } while (hi != hi2);

    return ((uint64_t)hi << 32) | lo;
}

/* ---------------- Part 3: lock-free queue ---------------- */

void spsc_init(spsc_t *q)
{
    atomic_init(&q->head, 0);
    atomic_init(&q->tail, 0);
}

bool spsc_put(spsc_t *q, uint32_t value)
{
    size_t head = atomic_load_explicit(&q->head, memory_order_relaxed);
    size_t next = (head + 1u) & (SPSC_SIZE - 1u);
    size_t tail = atomic_load_explicit(&q->tail, memory_order_acquire);

    if (next == tail) {
        return false;   /* full */
    }
    q->data[head] = value;
    atomic_store_explicit(&q->head, next, memory_order_release);
    return true;
}

bool spsc_get(spsc_t *q, uint32_t *out)
{
    size_t tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    size_t head = atomic_load_explicit(&q->head, memory_order_acquire);

    if (tail == head) {
        return false;   /* empty */
    }
    *out = q->data[tail];
    atomic_store_explicit(&q->tail, (tail + 1u) & (SPSC_SIZE - 1u), memory_order_release);
    return true;
}
