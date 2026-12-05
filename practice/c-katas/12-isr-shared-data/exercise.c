/*
 * Kata 12 - data shared with an interrupt. Your code goes here.
 * Read isr_shared.h (the three parts) and README.md first.
 */
#include "fake_hw.h"
#include "isr_shared.h"

/* ---------------- Part 1: critical section ---------------- */

void stats_take(stats_t *out)
{
    /* TODO:
     *   state = irq_save()                (not irq_disable!)
     *   copy count, sum and max from g_stats into *out
     *   set the three fields of g_stats to 0
     *   irq_restore(state)
     * Nothing else inside: no printf, no waiting.
     */
    out->count = 0;
    out->sum = 0;
    out->max = 0;
}

/* ---------------- Part 2: hi, lo, hi again ---------------- */

uint64_t timer_read64(void)
{
    /* TODO:
     *   do {
     *       hi  = gtimer_read_hi()
     *       lo  = gtimer_read_lo()
     *       hi2 = gtimer_read_hi()
     *   } while hi != hi2
     *   return hi in bits 63..32, lo in bits 31..0   (cast before shifting)
     */
    return 0;
}

/* ---------------- Part 3: lock-free queue ---------------- */

void spsc_init(spsc_t *q)
{
    /* TODO: head and tail = 0. atomic_init() or atomic_store_explicit(). */
    (void)q;
}

bool spsc_put(spsc_t *q, uint32_t value)
{
    /* TODO (producer):
     *   head = load own index           (memory_order_relaxed is enough)
     *   next = (head + 1) & (SPSC_SIZE - 1)
     *   tail = load the other index     (memory_order_acquire: the consumer
     *                                    has finished reading that slot)
     *   if next == tail: full, return false
     *   q->data[head] = value           (FIRST the data...)
     *   store next into q->head         (...THEN publish: memory_order_release)
     *   return true
     */
    (void)q;
    (void)value;
    return false;
}

bool spsc_get(spsc_t *q, uint32_t *out)
{
    /* TODO (consumer):
     *   tail = load own index           (relaxed)
     *   head = load the other index     (acquire: makes data[tail] visible)
     *   if tail == head: empty, return false
     *   *out = q->data[tail]
     *   store (tail + 1) & (SPSC_SIZE - 1) into q->tail   (release)
     *   return true
     */
    (void)q;
    (void)out;
    return false;
}
