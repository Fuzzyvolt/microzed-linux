/*
 * Kata 14 - model solution. Compare with your exercise.c after you finish.
 */
#include "startup.h"

/* ---------------- Part 1: before main() ---------------- */

void c_startup(const link_symbols_t *ls)
{
    const uint32_t *src = ls->sidata;
    uint32_t *dst = ls->sdata;

    while (dst < ls->edata) {
        *dst = *src;
        dst++;
        src++;
    }

    dst = ls->sbss;
    while (dst < ls->ebss) {
        *dst = 0;
        dst++;
    }
}

/* ---------------- Part 2: where does it live? ---------------- */

const section_t where_answers[WHERE_QUESTIONS] = {
    SEC_BSS,        /* 1: counter: no initial value, so 0 */
    SEC_DATA,       /* 2: limit = 100 */
    SEC_BSS,        /* 3: zeroed = 0: an explicit 0 is still all zeros */
    SEC_RODATA,     /* 4: const table[4] */
    SEC_DATA,       /* 5: greeting: the pointer is a variable (not const), set to the string's address */
    SEC_RODATA,     /* 6: the string literal "hello" */
    SEC_DATA,       /* 7: banner[] = "hi": a writable array with an initial value */
    SEC_TEXT,       /* 8: code */
    SEC_STACK,      /* 9: local (or only a register, when optimised) */
    SEC_BSS,        /* 10: static calls: lives for the whole program, starts at 0 */
    SEC_DATA,       /* 11: static seed = 7 */
    SEC_HEAP,       /* 12: malloc */
};

/* .data is in both: the variables live in RAM, their initial values in flash. */
const bool section_in_flash[SEC_COUNT] = {
    [SEC_TEXT] = true,
    [SEC_RODATA] = true,
    [SEC_DATA] = true,
    [SEC_BSS] = false,
    [SEC_STACK] = false,
    [SEC_HEAP] = false,
};

const bool section_in_ram[SEC_COUNT] = {
    [SEC_TEXT] = false,
    [SEC_RODATA] = false,
    [SEC_DATA] = true,
    [SEC_BSS] = true,
    [SEC_STACK] = true,
    [SEC_HEAP] = true,
};

/* ---------------- Part 3: stack painting ---------------- */

void stack_paint(uint32_t *bottom, size_t words)
{
    size_t i;

    for (i = 0; i < words; i++) {
        bottom[i] = STACK_FILL;
    }
}

size_t stack_unused_words(const uint32_t *bottom, size_t words)
{
    size_t count = 0;

    while (count < words && bottom[count] == STACK_FILL) {
        count++;
    }
    return count;
}
