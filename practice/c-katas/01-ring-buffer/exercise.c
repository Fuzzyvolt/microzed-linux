/*
 * Kata 01 - ring buffer. Your code goes here.
 * Read ring_buffer.h first (the picture and the rules), then README.md.
 *
 * Build and run the tests:   make
 * Compare with the answer:   make diff   (only after you are done!)
 */
#include "ring_buffer.h"

/*
 * Return the index that comes after 'index', going back to 0 after the
 * last slot. Write this first: rb_put and rb_get both need it.
 */
static size_t rb_next(size_t index)
{
    /* TODO: index + 1, wrapping to 0 when it reaches RB_SIZE.
     *       Use an if/else (or % RB_SIZE). */
    (void)index;
    return 0;
}

void rb_init(ring_buffer_t *rb)
{
    /* TODO: make the buffer empty (what must head and tail be?). */
    (void)rb;
}

bool rb_put(ring_buffer_t *rb, uint8_t byte)
{
    /* TODO:
     *   1. compute where head would go next
     *   2. if that is tail, the buffer is full: return false
     *   3. store the byte at the CURRENT head
     *   4. store the new head (don't forget this step!)
     */
    (void)rb;
    (void)byte;
    (void)rb_next;   /* remove this line once rb_next is used */
    return false;
}

bool rb_get(ring_buffer_t *rb, uint8_t *out)
{
    /* TODO:
     *   1. if head == tail the buffer is empty: return false, don't touch *out
     *   2. copy the byte at tail into *out
     *   3. store the new tail
     */
    (void)rb;
    (void)out;
    return false;
}

size_t rb_count(const ring_buffer_t *rb)
{
    /* TODO: number of bytes between tail and head.
     *       Careful when head has wrapped and is now smaller than tail:
     *       head - tail on size_t would underflow to a huge number. */
    (void)rb;
    return 0;
}
