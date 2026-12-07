/*
 * flash_wdg.ld - project 09's linker script. Given.
 *
 * common/stm32h735.ld with two changes:
 *   1. FLASH is 768 KB, not 1 MB: sectors 6 and 7 hold data, so the linker
 *      must never put code there. A program too big for 768 KB fails to
 *      link instead of being erased by its own settings store.
 *   2. A .noinit section in DTCM: the startup code neither copies nor
 *      zeroes it, so a value there survives a reset (kata 14, question 2).
 *      Not a power cut: RAM loses everything then.
 *
 *   FLASH 0x08000000                    DTCM RAM 0x20000000, 128 KB
 *   +----------------------+ 0x08000000 +----------------------+ 0x20020000
 *   | sectors 0..5: code   |            | stack 8 KB           |
 *   +----------------------+ 0x080C0000 |                      |
 *   | sector 6: scratch    |            | (free)               |
 *   +----------------------+ 0x080E0000 | .noinit  kept        |
 *   | sector 7: settings   |            | .bss     zeroed      |
 *   +----------------------+ 0x08100000 | .data    copied      |
 *                                       +----------------------+ 0x20000000
 */
ENTRY(Reset_Handler)

STACK_SIZE = 8K;

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 768K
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

    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > FLASH
    .ARM.exidx : { *(.ARM.exidx* .gnu.linkonce.armexidx.*) } > FLASH

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data) *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > DTCM AT> FLASH
    _sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss) *(.bss*) *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > DTCM

    /* Not between _sbss and _ebss: startup.c leaves it alone. */
    .noinit (NOLOAD) :
    {
        . = ALIGN(4);
        *(.noinit) *(.noinit*)
        . = ALIGN(4);
        _enoinit = .;
    } > DTCM

    _estack = ORIGIN(DTCM) + LENGTH(DTCM);
    _sstack = _estack - STACK_SIZE;
    end = _enoinit;

    _sflash = ORIGIN(FLASH);
    _eflash = ORIGIN(FLASH) + LENGTH(FLASH);

    ASSERT(_enoinit <= _sstack, "flash_wdg.ld: .data + .bss + .noinit + stack do not fit in DTCM")
}
