/*
 * boot.ld - the bootloader: flash sector 0 only. Given.
 *
 * If the bootloader grows past 128 KB, the link fails here instead of
 * silently running into slot A. The DTCM is limited to the lower 64 KB,
 * so the bootloader's stack top (_estack) is 0x20010000, not the app's
 * 0x20020000 (see sections.ld).
 */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 128K
    DTCM  (rw)  : ORIGIN = 0x20000000, LENGTH = 64K
}

INCLUDE sections.ld
