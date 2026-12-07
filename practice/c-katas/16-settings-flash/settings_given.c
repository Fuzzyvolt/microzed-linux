/*
 * Given for kata 16: the defaults, the v2 encoder, CRC-32 (your kata 03
 * answer) and little-endian helpers (kata 02). The STM32 project 09 links
 * this file too.
 */
#include "settings_store.h"

void settings_defaults(settings_t *s)
{
    s->boot_count = 0;
    s->sample_period_ms = 1000;
    s->led_brightness = 50;
    s->flags = 0;
    s->last_reset_cause = 0;
    s->alarm_limit_dc = 850;
}

void settings_encode(const settings_t *s, uint8_t payload[SETTINGS_V2_LEN])
{
    put_u32_le(&payload[0], s->boot_count);
    put_u16_le(&payload[4], s->sample_period_ms);
    payload[6] = s->led_brightness;
    payload[7] = s->flags;
    payload[8] = s->last_reset_cause;
    payload[9] = 0;                                     /* reserved */
    put_u16_le(&payload[10], (uint16_t)s->alarm_limit_dc);  /* the two's complement bits */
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
                crc = crc ^ 0xEDB88320u;
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

void put_u16_le(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)(value >> 8);
}

void put_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

uint16_t get_u16_le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

uint32_t get_u32_le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
