/*
 * Project 06 - where things live, and stack painting.
 * Your code goes here. Read memory.h and README.md first.
 */
#include "memory.h"

region_t where_is(const void *p)
{
    /* TODO: (uintptr_t)p against the five ranges in memory.h,
     * e.g. (uintptr_t)&_sdata <= a && a < (uintptr_t)&_edata -> REGION_DATA. */
    (void)p;
    return REGION_OTHER;
}

void stack_paint(void)
{
    /* TODO: write STACK_PAINT to every word from &_sstack up to (not
     * including) __get_MSP() - STACK_PAINT_MARGIN. */
}

uint32_t stack_unused_bytes(void)
{
    /* TODO: from &_sstack up, count the words still equal to STACK_PAINT;
     * stop at the first one that isn't (or at &_estack). Return bytes. */
    return 0;
}

bool stack_guard_ok(void)
{
    /* TODO: true if the bottom STACK_GUARD_BYTES still hold the pattern. */
    return false;
}
