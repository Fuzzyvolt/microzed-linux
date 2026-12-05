/*
 * Kata 01 - ring buffer. Model solution.
 */
#include "ring_buffer.h"

/* Index after 'index', wrapping to 0 after the last slot. */
static size_t rb_next(size_t index)
{
    size_t next = index + 1u;

    if (next == RB_SIZE) {
        next = 0u;
    }
    return next;
}

void rb_init(ring_buffer_t *rb)
{
    rb->head = 0u;
    rb->tail = 0u;
}

bool rb_put(ring_buffer_t *rb, uint8_t byte)
{
    size_t head = rb->head;
    size_t next = rb_next(head);

    if (next == rb->tail) {
        return false;               /* full: the byte is dropped */
    }

    rb->data[head] = byte;          /* write the data first...            */
    rb->head = next;                /* ...then publish it by moving head. */
    return true;
}

bool rb_get(ring_buffer_t *rb, uint8_t *out)
{
    size_t tail = rb->tail;

    if (tail == rb->head) {
        return false;               /* empty */
    }

    *out = rb->data[tail];          /* read the data first...               */
    rb->tail = rb_next(tail);       /* ...then free the slot by moving tail. */
    return true;
}

size_t rb_count(const ring_buffer_t *rb)
{
    size_t head = rb->head;
    size_t tail = rb->tail;
    size_t count;

    if (head >= tail) {
        count = head - tail;
    } else {
        /* head has wrapped: the bytes are tail..end, then 0..head-1 */
        count = RB_SIZE - tail + head;
    }
    return count;
}
