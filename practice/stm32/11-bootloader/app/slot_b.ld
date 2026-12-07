/*
 * slot_b.ld - the app, linked to run from slot B. Given.
 *
 * Slot B is 0x08080000..0x080DFFFF (sectors 4-6). Same layout as slot A.
 */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08080400, LENGTH = 384K - 1K
    DTCM  (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

INCLUDE sections.ld
