/*
 * Given for kata 08 (you wrote this in kata 03): CRC-32 (IEEE).
 */
#include "fw_image.h"

uint32_t crc32_ieee(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    int bit;

    for (i = 0; i < len; i++) {
        crc = crc ^ (uint32_t)data[i];
        for (bit = 0; bit < 8; bit++) {
            uint32_t low_bit_set = crc & 1u;
            crc = crc >> 1;
            if (low_bit_set != 0u) {
                crc = crc ^ 0xEDB88320u;
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}
