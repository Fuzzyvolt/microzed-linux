/*
 * warm_up.h - five small functions with pointers, a struct and volatile.
 * Do not change this file; write exercise.c.
 *
 *   int a = 5;
 *   int *p = &a;      p holds the address of a
 *   *p = 7;           a is 7 now
 *
 *   thermo_t t;       t.now     the field "now" of t itself
 *   thermo_t *q = &t; q->now    the field "now" of the struct q points to
 */
#ifndef WARM_UP_H
#define WARM_UP_H

#include <stdbool.h>
#include <stdint.h>

/* A thermometer that remembers the lowest and the highest value it saw. */
typedef struct {
    int now;    /* the newest value */
    int low;    /* the lowest one so far */
    int high;   /* the highest one so far */
} thermo_t;

/* Exchange the two numbers that a and b point to. */
void swap(int *a, int *b);

/* Start with one value. It is the newest, the lowest and the highest. */
void thermo_init(thermo_t *t, int first);

/* A new value came in. Keep all three fields right. */
void thermo_add(thermo_t *t, int value);

/*
 * Look for a byte in an array of len bytes. Found: put its position in *where
 * (the first one, if there are several) and return true. Not found: return
 * false and leave *where alone.
 */
bool find_byte(const uint8_t *data, int len, uint8_t wanted, int *where);

/*
 * An interrupt sets *ready to true at some moment. Look at it up to "looks"
 * times. Return true as soon as it is true, or false if it never was.
 */
bool wait_ready(const volatile bool *ready, uint32_t looks);

#endif /* WARM_UP_H */
