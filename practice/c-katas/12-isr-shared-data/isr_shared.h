/*
 * isr_shared.h - three ways to share data safely between an interrupt and
 * the main loop. Do not change this file; write exercise.c.
 *
 * The problem in one picture. The main loop copies a struct, then clears it:
 *
 *   main loop:  out = g_stats        g_stats.count = 0
 *                 (copy)       ^         (reset)
 *                              |
 *   ISR:                  g_stats.count++   <- this sample is lost forever
 *
 * An interrupt can arrive between ANY two instructions, even in the middle
 * of a C statement like "x++" (load, add, store). Three tools, one per part:
 *
 *   Part 1  critical section   turn interrupts off for a few instructions
 *   Part 2  read, check, retry  for a value the hardware changes by itself
 *   Part 3  lock-free queue     one writer per index, C11 atomics for order
 */
#ifndef ISR_SHARED_H
#define ISR_SHARED_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------------------------------
 * Part 1: statistics that an ISR updates and the main loop collects.
 *
 * stats_isr() (given, in fake_hw.c) runs in the interrupt:
 *     g_stats.count += 1;  g_stats.sum += sample;  if (sample > max) max = sample;
 *
 * stats_take() runs in the main loop. It must copy g_stats into *out and
 * reset g_stats to all zeros AS ONE STEP: no interrupt may run between the
 * copy and the reset, or in the middle of the copy.
 *
 * Use irq_save() / irq_restore() from fake_hw.h, not irq_disable() /
 * irq_enable(). The caller may already have interrupts off (a nested
 * critical section). Then stats_take() must leave them off:
 *
 *     state = irq_save();     interrupts off, remember if they were on
 *     ... a few instructions ...
 *     irq_restore(state);     back to what they were: on only if they were on
 *
 * Keep the critical section short: copy and reset, nothing else.
 */
typedef struct {
    volatile uint32_t count;    /* samples since the last stats_take() */
    volatile uint32_t sum;      /* their sum */
    volatile uint32_t max;      /* the largest one, 0 if none */
} stats_t;

extern stats_t g_stats;         /* defined in fake_hw.c, written by the ISR */

void stats_take(stats_t *out);

/* ------------------------------------------------------------------------
 * Part 2: read a 64-bit hardware counter through two 32-bit registers.
 *
 * The Zynq's Cortex-A9 global timer is a 64-bit counter that the hardware
 * increments by itself. A 32-bit CPU reads it as two registers: LO (bits
 * 31..0) and HI (bits 63..32). Between the two reads, LO can wrap and carry
 * into HI:
 *
 *   counter = 0x00000001_FFFFFFFF
 *   read HI  -> 0x00000001
 *                  (counter ticks to 0x00000002_00000000)
 *   read LO  -> 0x00000000
 *   result     0x00000001_00000000   <- 4.29 billion ticks in the past!
 *
 * Fix (from the Cortex-A9 MPCore TRM): read HI, read LO, read HI again.
 * If HI changed, a carry happened somewhere in between: start again.
 *
 * Use gtimer_read_hi() and gtimer_read_lo() from fake_hw.h.
 */
uint64_t timer_read64(void);

/* ------------------------------------------------------------------------
 * Part 3: single-producer single-consumer queue with C11 atomics.
 *
 * Kata 01's ring buffer again, with 32-bit items, but with the indices as
 * _Atomic and explicit memory orders instead of volatile:
 *
 *   producer (ISR or thread A)          consumer (main loop or thread B)
 *   1. data[head] = value               1. see head != tail   (acquire)
 *   2. publish head = next  (release)   2. read data[tail]
 *                                       3. give the slot back:
 *                                          tail = next        (release)
 *
 * release on a store: every write before it (the data!) is visible to a
 *                     thread that later sees the new index...
 * acquire on a load:  ...provided that thread loads the index with acquire.
 *
 * Each index has one writer. Loading your OWN index can be relaxed.
 * volatile is not enough: it does not stop the compiler from moving the
 * plain write to data[] after the volatile write to head, and it does
 * nothing about the CPU or the second core on the Zynq.
 *
 *   empty:  head == tail
 *   full:   the slot after head is tail (one slot stays unused, as in kata 01)
 */
#define SPSC_SIZE     16u                   /* slots, a power of two */
#define SPSC_CAPACITY (SPSC_SIZE - 1u)      /* items it can hold */

typedef struct {
    uint32_t data[SPSC_SIZE];
    _Atomic size_t head;    /* next slot to write. Only the producer writes it. */
    _Atomic size_t tail;    /* next slot to read. Only the consumer writes it. */
} spsc_t;

/* Make the queue empty. Called before either side starts. */
void spsc_init(spsc_t *q);

/* Producer only. Store one value; return false (change nothing) if full. */
bool spsc_put(spsc_t *q, uint32_t value);

/* Consumer only. Take the oldest value; return false (leave *out alone) if empty. */
bool spsc_get(spsc_t *q, uint32_t *out);

#endif /* ISR_SHARED_H */
