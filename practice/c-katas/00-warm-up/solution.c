/*
 * Kata 00 - C warm-up. Model solution.
 */
#include "warm_up.h"

void swap(int *a, int *b)
{
    int kept = *a;      /* without this copy, the first number would be lost */

    *a = *b;
    *b = kept;
}

void thermo_init(thermo_t *t, int first)
{
    t->now = first;
    t->low = first;
    t->high = first;
}

void thermo_add(thermo_t *t, int value)
{
    t->now = value;
    if (value < t->low) {
        t->low = value;
    }
    if (value > t->high) {
        t->high = value;
    }
}

bool find_byte(const uint8_t *data, int len, uint8_t wanted, int *where)
{
    for (int i = 0; i < len; i++) {
        if (data[i] == wanted) {
            *where = i;
            return true;    /* stop at the first one */
        }
    }
    return false;
}

bool wait_ready(const volatile bool *ready, uint32_t looks)
{
    for (uint32_t i = 0; i < looks; i++) {
        if (*ready) {       /* volatile: a fresh read every time */
            return true;
        }
    }
    return false;
}
