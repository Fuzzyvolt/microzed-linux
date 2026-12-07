/*
 * slot_a.ld - the app, linked to run from slot A. Given.
 *
 * Slot A is 0x08020000..0x0807FFFF (sectors 1-3). Its first 1 KB is the
 * image header and padding (made by host/mkimage after the link), so the
 * app's own flash starts 1 KB in. Compare with slot_b.ld: only ORIGIN
 * changes. Code linked for one slot does not run from the other.
 */
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08020400, LENGTH = 384K - 1K
    DTCM  (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

INCLUDE sections.ld
