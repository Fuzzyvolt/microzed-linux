/*
 * Kata 14 - startup code, memory sections, stack painting. Your code goes here.
 * Read startup.h (the memory picture) and README.md first.
 */
#include "startup.h"

/* ---------------- Part 1: before main() ---------------- */

void c_startup(const link_symbols_t *ls)
{
    /* TODO:
     *   src = ls->sidata, dst = ls->sdata
     *   while dst < ls->edata:  *dst++ = *src++      (copy .data)
     *   dst = ls->sbss
     *   while dst < ls->ebss:   *dst++ = 0           (zero .bss)
     * Use < and not <=: the end symbols point ONE PAST the last word.
     */
    (void)ls;
}

/* ---------------- Part 2: where does it live? ---------------- */

/*
 * TODO: one answer per question in where.c, in order:
 * SEC_TEXT, SEC_RODATA, SEC_DATA, SEC_BSS, SEC_STACK or SEC_HEAP.
 */
const section_t where_answers[WHERE_QUESTIONS] = {
    SEC_UNANSWERED,     /* 1: counter */
    SEC_UNANSWERED,     /* 2: limit = 100 */
    SEC_UNANSWERED,     /* 3: static zeroed = 0 */
    SEC_UNANSWERED,     /* 4: const table[4] */
    SEC_UNANSWERED,     /* 5: greeting, the pointer */
    SEC_UNANSWERED,     /* 6: the characters "hello" */
    SEC_UNANSWERED,     /* 7: char banner[] = "hi" */
    SEC_UNANSWERED,     /* 8: the code of tick() */
    SEC_UNANSWERED,     /* 9: local */
    SEC_UNANSWERED,     /* 10: static calls (inside tick) */
    SEC_UNANSWERED,     /* 11: static seed = 7 (inside tick) */
    SEC_UNANSWERED,     /* 12: the 64 bytes from malloc */
};

/*
 * TODO: true or false for each section, on a microcontroller.
 * Hint: one section takes space in BOTH flash and RAM. Which one, and why?
 */
const bool section_in_flash[SEC_COUNT] = {
    [SEC_TEXT] = false,
    [SEC_RODATA] = false,
    [SEC_DATA] = false,
    [SEC_BSS] = false,
    [SEC_STACK] = false,
    [SEC_HEAP] = false,
};

const bool section_in_ram[SEC_COUNT] = {
    [SEC_TEXT] = false,
    [SEC_RODATA] = false,
    [SEC_DATA] = false,
    [SEC_BSS] = false,
    [SEC_STACK] = false,
    [SEC_HEAP] = false,
};

/* ---------------- Part 3: stack painting ---------------- */

void stack_paint(uint32_t *bottom, size_t words)
{
    /* TODO: bottom[0] .. bottom[words - 1] = STACK_FILL */
    (void)bottom;
    (void)words;
}

size_t stack_unused_words(const uint32_t *bottom, size_t words)
{
    /* TODO:
     *   count = 0
     *   while count < words and bottom[count] == STACK_FILL: count++
     *   return count
     * Start at the bottom (the end the stack reaches LAST), and stop at the
     * first word that is not the pattern.
     */
    (void)bottom;
    (void)words;
    return 0;
}
