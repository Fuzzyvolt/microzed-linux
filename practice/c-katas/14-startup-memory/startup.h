/*
 * startup.h - what runs before main(), where variables live, and how much
 * stack a task really uses. Do not change this file; write exercise.c.
 *
 * Memory of a microcontroller (an STM32 here; a Zynq running bare-metal
 * code from OCM or DDR looks the same):
 *
 *   FLASH (keeps its content)         RAM (garbage at power-on)
 *   +--------------------+            +--------------------+  <- top of RAM
 *   | .text   code       |            | stack  (grows down)|
 *   | .rodata const data |            |   |                |
 *   | .data   INITIAL    | --copy-->  |   v                |
 *   |         VALUES     |            |                    |
 *   +--------------------+            | heap   (grows up)  |
 *                                     | .bss   zeroed      |
 *                                     | .data  copied      |
 *                                     +--------------------+
 *
 * int limit = 100;   lives in RAM (.data), but its 100 must come from flash.
 * int counter;       lives in RAM (.bss); C says it starts at 0, so someone
 *                    has to write the zeros.
 * That "someone" is the startup code, before main().
 */
#ifndef STARTUP_H
#define STARTUP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ------------------------------------------------------------------------
 * Part 1: the C startup code.
 *
 * The linker script defines these symbols (names from ST's linker scripts):
 *   _sidata  where the initial values of .data are stored in FLASH
 *   _sdata   first word of .data in RAM
 *   _edata   one past the last word of .data in RAM
 *   _sbss    first word of .bss in RAM
 *   _ebss    one past the last word of .bss in RAM
 *
 * On a real chip they are addresses you take with &_sdata. Here the test
 * passes them in a struct, pointing into fake flash and RAM arrays.
 * Both sections are a whole number of 32-bit words (the linker script aligns
 * them to 4). Either can be empty (start == end).
 */
typedef struct {
    const uint32_t *sidata;     /* initial values of .data, in flash */
    uint32_t *sdata;            /* .data in RAM: [sdata, edata) */
    uint32_t *edata;
    uint32_t *sbss;             /* .bss in RAM: [sbss, ebss) */
    uint32_t *ebss;
} link_symbols_t;

/* Copy .data from flash to RAM, then fill .bss with zeros. Touch nothing else. */
void c_startup(const link_symbols_t *ls);

/* ------------------------------------------------------------------------
 * Part 2: where does each variable live? Read where.c, then fill in
 * where_answers[] and section_in_flash[] / section_in_ram[] in exercise.c.
 */
typedef enum {
    SEC_UNANSWERED = 0,
    SEC_TEXT,       /* code */
    SEC_RODATA,     /* constants, string literals */
    SEC_DATA,       /* variables with a non-zero initial value */
    SEC_BSS,        /* variables that start at zero */
    SEC_STACK,      /* local variables of a function, while it runs */
    SEC_HEAP,       /* memory from malloc() */
    SEC_COUNT
} section_t;

#define WHERE_QUESTIONS 12

/* where_answers[0] is question 1 in where.c, and so on. */
extern const section_t where_answers[WHERE_QUESTIONS];

/* On a microcontroller, does this section take space in flash? In RAM?
 * Indexed by section_t (SEC_TEXT .. SEC_HEAP). Index 0 is not used. */
extern const bool section_in_flash[SEC_COUNT];
extern const bool section_in_ram[SEC_COUNT];

/* ------------------------------------------------------------------------
 * Part 3: stack painting, to measure the deepest stack use.
 *
 * At start-up, fill the whole stack with a known pattern. Later, the words
 * the program has used are overwritten; the ones never reached still hold
 * the pattern. The stack grows DOWN, from the top towards 'bottom':
 *
 *   bottom                                              top
 *   [A5A5A5A5 A5A5A5A5 A5A5A5A5 | 00000012 A5A5A5A5 0800F1C4 ... ]
 *    <-- never used: 3 words -->  <------ used at some point ------>
 *                                          ^ a used word that happens to
 *                                            hold the pattern value
 *
 * Count from the bottom up and stop at the first word that is not the
 * pattern. (Counting every pattern word would also count that one.)
 * FreeRTOS does exactly this in uxTaskGetStackHighWaterMark(); its fill
 * byte is 0xA5.
 */
#define STACK_FILL 0xA5A5A5A5u

/* Fill words [bottom, bottom + words) with STACK_FILL. */
void stack_paint(uint32_t *bottom, size_t words);

/* How many words at the bottom still hold STACK_FILL (0 = it was all used). */
size_t stack_unused_words(const uint32_t *bottom, size_t words);

#endif /* STARTUP_H */
