/*
 * Kata 12 - data shared with an interrupt. Your code goes here.
 * Read isr_shared.h (the three parts) and README.md first.
 *
 * Stuck? Hints for each function: practice/visual/isr-shared-data.html, "Your turn".
 */
#include "fake_hw.h"
#include "isr_shared.h"

/* ---------------- Part 1: critical section ---------------- */

void stats_take(stats_t *out)
{
    /* TODO: copy g_stats to *out and reset it, as one step that no interrupt
     *       can split. The caller may already have interrupts off: leave them
     *       the way you found them. */
    out->count = 0;
    out->sum = 0;
    out->max = 0;
}

/* ---------------- Part 2: hi, lo, hi again ---------------- */

uint64_t timer_read64(void)
{
    /* TODO: a correct 64-bit value, even if LO wraps between your reads. */
    return 0;
}

/* ---------------- Part 3: lock-free queue ---------------- */

void spsc_init(spsc_t *q)
{
    /* TODO: make the queue empty. */
    (void)q;
}

bool spsc_put(spsc_t *q, uint32_t value)
{
    /* TODO: producer: store one value, or return false and change nothing if full.
     *       Kata 01's logic; the new part is choosing a memory order for each
     *       load and store of an index. */
    (void)q;
    (void)value;
    return false;
}

bool spsc_get(spsc_t *q, uint32_t *out)
{
    /* TODO: consumer: take the oldest value, or return false and leave *out
     *       alone if empty. Same question about the memory orders. */
    (void)q;
    (void)out;
    return false;
}
