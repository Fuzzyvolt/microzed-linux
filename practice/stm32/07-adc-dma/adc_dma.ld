/*
 * adc_dma.ld - project 07: the common linker script, plus AXI SRAM for
 * buffers the DMA writes. Given.
 *
 *   DTCM     0x20000000  .data, .bss, stack (common/stm32h735.ld)
 *                        fast, never cached, but DMA1 and DMA2 can't reach it
 *   AXI SRAM 0x24000000  .dma_buffer (here): DMA1 reaches it, the CPU reads
 *                        it through the D-cache
 *
 * Put a variable there with __attribute__((section(".dma_buffer"))).
 * The section is NOLOAD: the startup code doesn't copy or zero it.
 */
MEMORY
{
    AXISRAM (rw) : ORIGIN = 0x24000000, LENGTH = 128K
}

INCLUDE stm32h735.ld

SECTIONS
{
    .dma_buffer (NOLOAD) :
    {
        . = ALIGN(32);
        _sdma_buffer = .;
        *(.dma_buffer) *(.dma_buffer*)
        . = ALIGN(32);
        _edma_buffer = .;
    } > AXISRAM
}
