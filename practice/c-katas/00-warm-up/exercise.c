/*
 * Kata 00 - C warm-up. Your code goes here.
 * Read warm_up.h first (the rules), then README.md.
 *
 * Build and run the tests:   make
 * Compare with the answer:   make diff   (only after you are done!)
 *
 * The lines "(void)a;" only keep the compiler quiet about variables that are
 * not used yet. Delete them when you write the function.
 *
 * Stuck? Hints for each function: practice/visual/c-warm-up.html, "Your turn".
 */
#include "warm_up.h"

void swap(int *a, int *b)
{
    /* TODO: exchange the two numbers that a and b point to. */
    (void)a;
    (void)b;
}

void thermo_init(thermo_t *t, int first)
{
    /* TODO: first is the newest, the lowest and the highest value. */
    (void)t;
    (void)first;
}

void thermo_add(thermo_t *t, int value)
{
    /* TODO: store the new value, and keep low and high right. */
    (void)t;
    (void)value;
}

bool find_byte(const uint8_t *data, int len, uint8_t wanted, int *where)
{
    /* TODO: find the first byte that equals wanted. Say where it is, or
     *       return false and leave *where alone. */
    (void)data;
    (void)len;
    (void)wanted;
    (void)where;
    return false;
}

bool wait_ready(const volatile bool *ready, uint32_t looks)
{
    /* TODO: look at *ready up to "looks" times, and stop when it is true. */
    (void)ready;
    (void)looks;
    return false;
}
