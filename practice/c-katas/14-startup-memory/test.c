/*
 * Tests for kata 14 - startup code, sections, stack painting.
 * Do not edit; fix exercise.c instead.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "startup.h"

#define GARBAGE 0xCDCDCDCDu     /* what "RAM at power-on" holds in this test */
#define GUARD   0x11111111u

/* ---------------- Part 1 ---------------- */

/* Check one RAM array word by word against what it should be; report the first difference. */
static void check_words(const char *what, const uint32_t *expected, const uint32_t *actual, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++) {
        if (expected[i] != actual[i]) {
            check_record_fail(what);
            printf("ram[%zu]: expected 0x%08X, got 0x%08X\n", i,
                   (unsigned int)expected[i], (unsigned int)actual[i]);
            return;
        }
    }
    check_record_pass(what);
}

/*
 * Fake flash holds the .data initial values at flash[8..8+data_words).
 * Fake RAM: .data at ram[data_at..], .bss at ram[bss_at..], the rest must
 * keep its power-on garbage.
 */
static void run_startup(const char *what, size_t data_at, size_t data_words,
                        size_t bss_at, size_t bss_words)
{
    uint32_t flash[16];
    uint32_t flash_copy[16];
    uint32_t ram[32];
    uint32_t expected[32];
    link_symbols_t ls;
    size_t i;

    for (i = 0; i < 16; i++) {
        flash[i] = 0xF1A50000u + (uint32_t)i;   /* "FLASh" + index */
    }
    memcpy(flash_copy, flash, sizeof(flash));
    for (i = 0; i < 32; i++) {
        ram[i] = GARBAGE;
        expected[i] = GARBAGE;
    }
    for (i = 0; i < data_words; i++) {
        expected[data_at + i] = flash[8 + i];
    }
    for (i = 0; i < bss_words; i++) {
        expected[bss_at + i] = 0;
    }

    ls.sidata = &flash[8];
    ls.sdata = &ram[data_at];
    ls.edata = &ram[data_at + data_words];
    ls.sbss = &ram[bss_at];
    ls.ebss = &ram[bss_at + bss_words];
    c_startup(&ls);

    check_words(what, expected, ram, 32);
    check_bytes("flash not changed", (const uint8_t *)flash_copy, (const uint8_t *)flash, sizeof(flash));
}

static void test_startup(void)
{
    check_section("part 1: c_startup copies .data and zeroes .bss, nothing else");
    run_startup(".data = ram[2..7) from flash, .bss = ram[7..15), the rest untouched", 2, 5, 7, 8);
    run_startup("a single word of each: .data = ram[4], .bss = ram[5]", 4, 1, 5, 1);
    run_startup("no .data at all (sdata == edata)", 10, 0, 10, 6);
    run_startup("no .bss at all (sbss == ebss)", 3, 6, 9, 0);
    run_startup("both empty: nothing changes", 6, 0, 6, 0);
}

/* ---------------- Part 2 ---------------- */

static const char *section_name(section_t s)
{
    switch (s) {
    case SEC_TEXT:   return ".text";
    case SEC_RODATA: return ".rodata";
    case SEC_DATA:   return ".data";
    case SEC_BSS:    return ".bss";
    case SEC_STACK:  return "stack";
    case SEC_HEAP:   return "heap";
    case SEC_UNANSWERED:
    case SEC_COUNT:
    default:         return "(no answer)";
    }
}

static void test_where(void)
{
    static const struct {
        const char *item;
        section_t answer;
    } quiz[WHERE_QUESTIONS] = {
        { "int counter;", SEC_BSS },
        { "int limit = 100;", SEC_DATA },
        { "static int zeroed = 0;", SEC_BSS },
        { "const int table[4] = {1, 2, 3, 4};", SEC_RODATA },
        { "const char *greeting = \"hello\";  (the pointer)", SEC_DATA },
        { "the characters \"hello\"", SEC_RODATA },
        { "char banner[] = \"hi\";", SEC_DATA },
        { "the code of tick()", SEC_TEXT },
        { "int local = 5;  (inside tick)", SEC_STACK },
        { "static int calls;  (inside tick)", SEC_BSS },
        { "static int seed = 7;  (inside tick)", SEC_DATA },
        { "malloc(64)", SEC_HEAP },
    };
    char name[120];
    int i;
    int s;

    check_section("part 2: where does each item in where.c live?");
    for (i = 0; i < WHERE_QUESTIONS; i++) {
        snprintf(name, sizeof(name), "%2d  %s", i + 1, quiz[i].item);
        if (where_answers[i] == quiz[i].answer) {
            check_record_pass(name);
        } else {
            check_record_fail(name);
            printf("your answer: %s\n", section_name(where_answers[i]));
        }
    }

    check_section("part 2: on a microcontroller, which sections take flash, which RAM?");
    for (s = SEC_TEXT; s < SEC_COUNT; s++) {
        snprintf(name, sizeof(name), "%-8s in flash: %s", section_name((section_t)s),
                 section_in_flash[s] ? "yes" : "no");
        if (section_in_flash[s] == (s == SEC_TEXT || s == SEC_RODATA || s == SEC_DATA)) {
            check_record_pass(name);
        } else {
            check_record_fail(name);
            printf("think again\n");
        }
        snprintf(name, sizeof(name), "%-8s in RAM:   %s", section_name((section_t)s),
                 section_in_ram[s] ? "yes" : "no");
        if (section_in_ram[s] == (s == SEC_DATA || s == SEC_BSS || s == SEC_STACK || s == SEC_HEAP)) {
            check_record_pass(name);
        } else {
            check_record_fail(name);
            printf("think again\n");
        }
    }
}

/* ---------------- Part 3 ---------------- */

#define STACK_WORDS 64u

static void test_stack(void)
{
    /* guard, 64 words of "stack", guard */
    uint32_t mem[STACK_WORDS + 2u];
    uint32_t *stack = &mem[1];
    bool all_fill = true;
    size_t i;

    check_section("part 3: stack painting and high-water mark (64-word stack)");
    for (i = 0; i < STACK_WORDS + 2u; i++) {
        mem[i] = GUARD;
    }
    stack_paint(stack, STACK_WORDS);
    for (i = 0; i < STACK_WORDS; i++) {
        all_fill = all_fill && stack[i] == STACK_FILL;
    }
    check_true("stack_paint fills all 64 words with 0xA5A5A5A5", all_fill);
    check_u32("the word below the stack is not touched", GUARD, mem[0]);
    check_u32("the word above the stack is not touched", GUARD, mem[STACK_WORDS + 1u]);

    check_int("freshly painted: 64 words unused", 64, (long)stack_unused_words(stack, STACK_WORDS));

    /* The program runs: the top 20 words (44..63) get used. The stack grows
     * down, so the top is used first. One saved value happens to be 0xA5A5A5A5. */
    for (i = 44; i < STACK_WORDS; i++) {
        stack[i] = 0x08000000u + (uint32_t)i;
    }
    stack[50] = STACK_FILL;
    check_int("top 20 words used: 44 unused (a used word equal to the pattern is not 'unused')",
              44, (long)stack_unused_words(stack, STACK_WORDS));

    /* The method's blind spot: if the two deepest words used happen to hold
     * 0xA5A5A5A5, they look never used, and the answer is 2 words too high. */
    stack[44] = STACK_FILL;
    stack[45] = STACK_FILL;
    check_int("the two deepest used words happen to hold the pattern: they look unused, 46",
              46, (long)stack_unused_words(stack, STACK_WORDS));

    stack[0] = 0x12345678u;
    check_int("the bottom word was reached: 0 unused (time to make the stack bigger!)",
              0, (long)stack_unused_words(stack, STACK_WORDS));

    check_int("a stack of 0 words: 0 unused", 0, (long)stack_unused_words(stack, 0));
}

int main(void)
{
    printf("Kata 14 - startup code, memory sections, stack painting\n");
    test_startup();
    test_where();
    test_stack();
    return check_summary();
}
