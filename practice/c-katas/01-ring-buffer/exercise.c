/*
 * Kata 01 - ring buffer. Your code goes here.
 * Read ring_buffer.h first (the picture and the rules), then README.md.
 *
 * Build and run the tests:   make
 * Compare with the answer:   make diff   (only after you are done!)
 *
 * Stuck? Hints for each function: practice/visual/ring-buffer.html, "Your turn".
 */
#include "ring_buffer.h"

/*
 * Return the index that comes after 'index', going back to 0 after the
 * last slot. Write this first: rb_put and rb_get both need it.
 */
static size_t rb_next(size_t index)
{
    /* TODO: the index after this one. The buffer is a circle of RB_SIZE slots. */
    (void)index;
    return 0;
}

void rb_init(ring_buffer_t *rb)
{
    /* TODO: make the buffer empty. */
    (void)rb;
}

bool rb_put(ring_buffer_t *rb, uint8_t byte)
{
    /* TODO: store one byte, or refuse and change nothing if the buffer is full.
     *       The main loop may run rb_get at any moment: what must be true
     *       before it can see the new byte? */
    (void)rb;
    (void)byte;
    (void)rb_next;   /* remove this line once rb_next is used */
    return false;
}

bool rb_get(ring_buffer_t *rb, uint8_t *out)
{
    /* TODO: take the oldest byte, or return false and leave *out alone if empty. */
    (void)rb;
    (void)out;
    return false;
}

size_t rb_count(const ring_buffer_t *rb)
{
    /* TODO: how many bytes are waiting (0 .. RB_CAPACITY), wrapped or not. */
    (void)rb;
    return 0;
}
