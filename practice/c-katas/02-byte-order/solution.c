/*
 * Kata 02 - byte order. Model solution.
 */
#include "byte_order.h"

void put_u16_be(uint8_t *buf, uint16_t value)
{
    buf[0] = (uint8_t)(value >> 8);     /* shift first, then keep 8 bits */
    buf[1] = (uint8_t)(value & 0xFFu);
}

uint16_t get_u16_be(const uint8_t *buf)
{
    uint16_t high = (uint16_t)buf[0];
    uint16_t low  = (uint16_t)buf[1];
    uint16_t value = (uint16_t)((high << 8) | low);

    return value;
}

void put_u32_be(uint8_t *buf, uint32_t value)
{
    buf[0] = (uint8_t)(value >> 24);
    buf[1] = (uint8_t)(value >> 16);
    buf[2] = (uint8_t)(value >> 8);
    buf[3] = (uint8_t)(value);
}

uint32_t get_u32_be(const uint8_t *buf)
{
    /* Widen to uint32_t first: (uint32_t)0xFF << 24 is fine,
     * but plain buf[0] << 24 would be a signed int overflow. */
    uint32_t byte3 = (uint32_t)buf[0] << 24;
    uint32_t byte2 = (uint32_t)buf[1] << 16;
    uint32_t byte1 = (uint32_t)buf[2] << 8;
    uint32_t byte0 = (uint32_t)buf[3];
    uint32_t value = byte3 | byte2 | byte1 | byte0;

    return value;
}

void put_u32_le(uint8_t *buf, uint32_t value)
{
    buf[0] = (uint8_t)(value);
    buf[1] = (uint8_t)(value >> 8);
    buf[2] = (uint8_t)(value >> 16);
    buf[3] = (uint8_t)(value >> 24);
}

uint32_t get_u32_le(const uint8_t *buf)
{
    uint32_t byte0 = (uint32_t)buf[0];
    uint32_t byte1 = (uint32_t)buf[1] << 8;
    uint32_t byte2 = (uint32_t)buf[2] << 16;
    uint32_t byte3 = (uint32_t)buf[3] << 24;
    uint32_t value = byte3 | byte2 | byte1 | byte0;

    return value;
}
