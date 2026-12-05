/*
 * ring_buffer.h - byte FIFO for a UART receive interrupt (producer) and the
 * main loop (consumer). Do not change this file; write exercise.c.
 *
 *   data[]:  [ 0 ][ 1 ][ 2 ][ 3 ][ 4 ][ 5 ][ 6 ][ 7 ]
 *                      ^tail          ^head
 *                      next byte      next free slot
 *                      to read        to write
 *
 *   empty:  head == tail
 *   full:   the slot after head is tail  -> one slot always stays unused,
 *           so 8 slots hold at most 7 bytes. That is what lets "empty" and
 *           "full" look different without a separate counter.
 *
 * head is only written by rb_put (the ISR), tail only by rb_get (main loop).
 * They are volatile because the other side changes them behind the
 * compiler's back.
 */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RB_SIZE 8u                  /* number of slots */
#define RB_CAPACITY (RB_SIZE - 1u)  /* bytes it can hold */

typedef struct {
    uint8_t data[RB_SIZE];
    volatile size_t head;   /* index of the next slot to write */
    volatile size_t tail;   /* index of the next slot to read  */
} ring_buffer_t;

/* Make the buffer empty. */
void rb_init(ring_buffer_t *rb);

/* Store one byte. Return false (and change nothing) if the buffer is full. */
bool rb_put(ring_buffer_t *rb, uint8_t byte);

/* Take the oldest byte into *out. Return false (and leave *out alone) if empty. */
bool rb_get(ring_buffer_t *rb, uint8_t *out);

/* Number of bytes waiting to be read (0 .. RB_CAPACITY). */
size_t rb_count(const ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
