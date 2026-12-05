/*
 * Given for kata 04 (you wrote this in kata 03): CRC-16/CCITT-FALSE.
 */
#include "frame.h"

uint16_t crc16_ccitt_false(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    size_t i;
    int bit;

    for (i = 0; i < len; i++) {
        crc = (uint16_t)(crc ^ (uint16_t)((uint16_t)data[i] << 8));
        for (bit = 0; bit < 8; bit++) {
            uint16_t top_bit_set = (uint16_t)(crc & 0x8000u);
            crc = (uint16_t)(crc << 1);
            if (top_bit_set != 0u) {
                crc = (uint16_t)(crc ^ 0x1021u);
            }
        }
    }
    return crc;
}
