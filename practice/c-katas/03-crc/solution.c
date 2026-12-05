/*
 * Kata 03 - CRC-16/CCITT-FALSE and CRC-32. Model solution (bitwise, no table).
 */
#include "crc.h"

#define CRC16_POLY       0x1021u
#define CRC32_POLY_REFL  0xEDB88320u

uint16_t crc16_ccitt_update(uint16_t crc, const uint8_t *data, size_t len)
{
    size_t i;
    int bit;

    for (i = 0; i < len; i++) {
        uint16_t byte_in_high = (uint16_t)((uint16_t)data[i] << 8);
        crc = (uint16_t)(crc ^ byte_in_high);

        for (bit = 0; bit < 8; bit++) {
            uint16_t top_bit_set = (uint16_t)(crc & 0x8000u);
            crc = (uint16_t)(crc << 1);             /* the old bit 15 falls off */
            if (top_bit_set != 0u) {
                crc = (uint16_t)(crc ^ CRC16_POLY);
            }
        }
    }
    return crc;
}

uint16_t crc16_ccitt_false(const uint8_t *data, size_t len)
{
    uint16_t crc = crc16_ccitt_update(CRC16_CCITT_INIT, data, len);

    return crc;     /* final XOR is 0x0000 */
}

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
                crc = crc ^ CRC32_POLY_REFL;
            }
        }
    }

    crc = crc ^ 0xFFFFFFFFu;
    return crc;
}
