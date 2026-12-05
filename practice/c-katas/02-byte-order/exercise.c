/*
 * Kata 02 - byte order. Your code goes here.
 * Read byte_order.h and README.md first.
 *
 * Two traps this kata is built around:
 *
 *  1. Cast before shift, in put:
 *        (uint8_t)value >> 24      casts FIRST (keeps the low byte), then shifts -> 0
 *        (uint8_t)(value >> 24)    shifts first, then keeps the low byte -> right
 *
 *  2. Integer promotion, in get:
 *        buf[0] << 24              buf[0] becomes a signed int first. If buf[0] is
 *                                  0x80 or more, the result does not fit in an int:
 *                                  undefined behaviour (the sanitizer stops the test).
 *        (uint32_t)buf[0] << 24    widen to uint32_t first, then shift -> right
 */
#include "byte_order.h"

void put_u16_be(uint8_t *buf, uint16_t value)
{
    /* TODO: buf[0] = high byte, buf[1] = low byte */
    (void)buf;
    (void)value;
}

uint16_t get_u16_be(const uint8_t *buf)
{
    /* TODO: build the value from buf[0] (high) and buf[1] (low) */
    (void)buf;
    return 0;
}

void put_u32_be(uint8_t *buf, uint32_t value)
{
    /* TODO: buf[0] = bits 31..24, buf[1] = bits 23..16, buf[2] = 15..8, buf[3] = 7..0
     *       One line per byte. Watch the cast-before-shift trap. */
    (void)buf;
    (void)value;
}

uint32_t get_u32_be(const uint8_t *buf)
{
    /* TODO: widen each byte to uint32_t BEFORE shifting it into place,
     *       one named variable per byte, then OR them together. */
    (void)buf;
    return 0;
}

void put_u32_le(uint8_t *buf, uint32_t value)
{
    /* TODO: same as put_u32_be, but buf[0] gets the LOW byte */
    (void)buf;
    (void)value;
}

uint32_t get_u32_le(const uint8_t *buf)
{
    /* TODO: same as get_u32_be, but buf[0] is the LOW byte */
    (void)buf;
    return 0;
}
