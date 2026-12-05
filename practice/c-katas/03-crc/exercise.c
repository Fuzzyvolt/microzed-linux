/*
 * Kata 03 - CRC-16/CCITT-FALSE and CRC-32. Your code goes here.
 * The algorithm for each is in crc.h (read the table there first).
 */
#include "crc.h"

uint16_t crc16_ccitt_update(uint16_t crc, const uint8_t *data, size_t len)
{
    /* TODO: for each byte (indexed for loop over 0..len-1):
     *         XOR the byte into the HIGH byte of crc
     *         then 8 times: look at bit 15, shift left by 1, XOR 0x1021 if the bit was set
     *       Keep crc a uint16_t: cast after each shift so bits above 15 are dropped
     *       (-Wconversion will remind you). */
    (void)data;
    (void)len;
    return crc;
}

uint16_t crc16_ccitt_false(const uint8_t *data, size_t len)
{
    /* TODO: start from CRC16_CCITT_INIT, use crc16_ccitt_update.
     *       Final XOR is 0, so nothing to do at the end. */
    (void)data;
    (void)len;
    return 0;
}

uint32_t crc32_ieee(const uint8_t *data, size_t len)
{
    /* TODO: start from 0xFFFFFFFF
     *       for each byte: XOR the byte into the LOW byte of crc,
     *                      then 8 times: look at bit 0, shift RIGHT by 1,
     *                      XOR 0xEDB88320 if the bit was set
     *       at the end: XOR with 0xFFFFFFFF */
    (void)data;
    (void)len;
    return 0;
}
