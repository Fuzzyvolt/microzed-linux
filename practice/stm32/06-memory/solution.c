/*
 * Project 06 - model solution.
 */
#include "memory.h"

static bool in_range(uintptr_t a, const uint32_t *start, const uint32_t *end)
{
    return a >= (uintptr_t)start && a < (uintptr_t)end;
}

region_t where_is(const void *p)
{
    uintptr_t a = (uintptr_t)p;

    if (in_range(a, &_sflash, &_eflash)) {
        return REGION_FLASH;
    }
    if (in_range(a, &_sdata, &_edata)) {
        return REGION_DATA;
    }
    if (in_range(a, &_sbss, &_ebss)) {
        return REGION_BSS;
    }
    if (in_range(a, &_sstack, &_estack)) {
        return REGION_STACK;
    }
    return REGION_OTHER;
}

void stack_paint(void)
{
    uint32_t *word = &_sstack;
    uintptr_t stop = __get_MSP() - STACK_PAINT_MARGIN;

    while ((uintptr_t)word < stop) {
        *word = STACK_PAINT;
        word++;
    }
}

uint32_t stack_unused_bytes(void)
{
    const uint32_t *word = &_sstack;

    while (word < &_estack && *word == STACK_PAINT) {
        word++;
    }
    return (uint32_t)((uintptr_t)word - (uintptr_t)&_sstack);
}

bool stack_guard_ok(void)
{
    return stack_unused_bytes() >= STACK_GUARD_BYTES;
}
