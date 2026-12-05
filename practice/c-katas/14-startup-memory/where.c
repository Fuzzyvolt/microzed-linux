/*
 * where.c - the quiz for part 2. Given: do not change.
 *
 * For each numbered item, decide where it lives:
 *   text, rodata, data, bss, stack or heap.
 * Write your answers into where_answers[] in exercise.c.
 *
 * Then check the ones the compiler can show you:
 *     make where
 * (stack and heap memory don't exist until the program runs, so they are
 * not in the object file.)
 *
 * This file is not linked into the tests; it only has to compile.
 */
#include <stdint.h>
#include <stdlib.h>

int counter;                            /* 1: counter */
int limit = 100;                        /* 2: limit */
static int zeroed = 0;                  /* 3: zeroed (explicitly = 0) */
const int table[4] = { 1, 2, 3, 4 };    /* 4: table */
const char *greeting = "hello";         /* 5: greeting, the pointer itself */
                                        /* 6: the characters h e l l o \0 */
char banner[] = "hi";                   /* 7: banner */

void tick(void)                         /* 8: the machine code of tick() */
{
    int local = 5;                      /* 9: local */
    static int calls;                   /* 10: calls */
    static int seed = 7;                /* 11: seed */
    uint8_t *buf = malloc(64);          /* 12: the 64 bytes buf points to */

    calls = calls + 1;
    seed = seed * 31 + local;
    counter = counter + zeroed + table[calls & 3] + greeting[0] + banner[0];
    if (buf != NULL) {
        buf[0] = (uint8_t)seed;
        limit = limit + buf[0];
    }
    free(buf);
}
