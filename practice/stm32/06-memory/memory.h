/*
 * memory.h - project 06: where things live, and how much stack you use.
 * Do not change this file; write exercise.c.
 *
 * Kata 14 on the chip. The linker script (common/stm32h735.ld) defines
 * symbols at the edges of each region. Only their ADDRESS means something:
 *
 *   extern uint32_t _sdata;      (uintptr_t)&_sdata is where .data starts
 *
 *   FLASH  _sflash .. _eflash    code, constants, string literals
 *   DTCM   _sdata  .. _edata     .data: globals with a starting value
 *          _sbss   .. _ebss      .bss:  globals that start at zero
 *          _sstack .. _estack    the stack (8 KB, grows DOWN from _estack)
 *
 * Each range includes its start and excludes its end.
 *
 * ------------------------------------------------------------------------
 * Part 1: where_is(p) says which region an address is in.
 *
 * Compare addresses as uintptr_t numbers. (In C, comparing pointers to
 * different objects with < is undefined; comparing numbers is fine.)
 *
 * ------------------------------------------------------------------------
 * Part 2: stack painting. How deep has the stack ever been?
 *
 *        _estack ->  +-----------+
 *                    | in use    |  main(), and whatever it called
 *            SP  ->  +-----------+
 *                    | (margin)  |  STACK_PAINT_MARGIN bytes, left alone
 *                    +-----------+
 *                    | DEADBEEF  |  stack_paint(): fill with a pattern
 *                    | DEADBEEF  |
 *        _sstack ->  +-----------+
 *
 * Later, count the words that still hold the pattern, from _sstack up:
 * everything above them was used at some point. That's the "high-water
 * mark". The bottom STACK_GUARD_BYTES are a guard zone: if any of it was
 * overwritten, the stack came very close to overflowing, or did overflow.
 */
#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>
#include <stdint.h>

#include "board.h"

extern uint32_t _sflash, _eflash, _sdata, _edata, _sbss, _ebss, _sstack, _estack;
extern uint32_t _sidata;    /* where the starting values of .data are kept, in flash */

typedef enum {
    REGION_FLASH,
    REGION_DATA,
    REGION_BSS,
    REGION_STACK,
    REGION_OTHER,       /* peripherals, other RAM, the gap between .bss and the stack */
} region_t;

region_t where_is(const void *p);           /* part 1 */

#define STACK_PAINT        0xDEADBEEFu
#define STACK_PAINT_MARGIN 64u              /* bytes below SP not painted */
#define STACK_GUARD_BYTES  256u

void stack_paint(void);                     /* part 2: _sstack up to SP - margin */
uint32_t stack_unused_bytes(void);          /* painted words from _sstack up, in bytes */
bool stack_guard_ok(void);                  /* the bottom STACK_GUARD_BYTES still painted */

#endif /* MEMORY_H */
