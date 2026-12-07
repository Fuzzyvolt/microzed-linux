/*
 * stm32h735.ld - where everything goes in memory. Given.
 *
 * Kata 14's picture, for the real chip:
 *
 *   FLASH 0x08000000, 1 MB          DTCM RAM 0x20000000, 128 KB
 *   +----------------------+        +----------------------+ 0x20020000 = _estack
 *   | .isr_vector          |        | stack (8 KB, grows   |
 *   | .text   code         |        |   down)              | _sstack
 *   | .rodata constants    |        |                      |
 *   | .data initial values | -----> | (free)               |
 *   +----------------------+  copy  | .bss   zeroed        |
 *                                   | .data                |
 *                                   +----------------------+ 0x20000000
 *
 * DTCM is the Cortex-M7's tightly coupled data RAM: no cache, no wait
 * states. (The DMA controllers can't reach it, which no project here needs.)
 */
ENTRY(Reset_Handler)

STACK_SIZE = 8K;

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 1024K
    DTCM  (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text) *(.text*)
        . = ALIGN(4);
    } > FLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata) *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Unwind tables that may come with libgcc; unused by C code but must go somewhere. */
    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > FLASH
    .ARM.exidx : { *(.ARM.exidx* .gnu.linkonce.armexidx.*) } > FLASH

    /* Runs in DTCM, stored in FLASH: the startup code copies it. */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data) *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > DTCM AT> FLASH
    _sidata = LOADADDR(.data);

    /* Only in DTCM: the startup code fills it with zeros. */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss) *(.bss*) *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > DTCM

    /* The stack: the top STACK_SIZE bytes of DTCM. */
    _estack = ORIGIN(DTCM) + LENGTH(DTCM);
    _sstack = _estack - STACK_SIZE;
    end = _ebss;        /* for newlib, if anything ever asks for a heap */

    /* All of flash, for project 06's where_is(). */
    _sflash = ORIGIN(FLASH);
    _eflash = ORIGIN(FLASH) + LENGTH(FLASH);

    ASSERT(_ebss <= _sstack, "stm32h735.ld: .data + .bss + stack do not fit in DTCM")
}
