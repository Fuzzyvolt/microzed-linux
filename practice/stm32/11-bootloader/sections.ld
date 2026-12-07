/*
 * sections.ld - what goes where, shared by the bootloader and the app.
 * Given. The same sections as common/stm32h735.ld; only MEMORY differs,
 * and each program sets that in its own small script:
 *
 *   boot/boot.ld     FLASH 0x08000000, 128 KB (sector 0)   DTCM lower 64 KB
 *   app/slot_a.ld    FLASH 0x08020400  (slot A + 1 KB)      DTCM all 128 KB
 *   app/slot_b.ld    FLASH 0x08080400  (slot B + 1 KB)      DTCM all 128 KB
 *
 * The bootloader keeps its stack in the lower half of DTCM on purpose. If
 * boot_jump() forgets to load MSP, the app runs on the bootloader's stack,
 * and the app's check sees the wrong address.
 */
ENTRY(Reset_Handler)

STACK_SIZE = 8K;

SECTIONS
{
    /* First in FLASH: the address VTOR must point to. */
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

    _estack = ORIGIN(DTCM) + LENGTH(DTCM);
    _sstack = _estack - STACK_SIZE;
    end = _ebss;

    ASSERT(_ebss <= _sstack, "sections.ld: .data + .bss + stack do not fit in DTCM")
    /* VTOR ignores the low bits: the table must start on a 1 KB boundary. */
    ASSERT((ADDR(.isr_vector) & 0x3FF) == 0, "sections.ld: vector table not 1 KB aligned")
}
