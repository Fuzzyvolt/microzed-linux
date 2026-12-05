/*
 * byte_order.h - put numbers into a byte buffer and read them back, in a
 * fixed byte order, whatever the CPU's own order is. Do not change this
 * file; write exercise.c.
 *
 *   value 0x12345678
 *
 *   big-endian    buf: [0]=0x12 [1]=0x34 [2]=0x56 [3]=0x78   (most significant first:
 *                                                             Modbus, network order)
 *   little-endian buf: [0]=0x78 [1]=0x56 [2]=0x34 [3]=0x12   (least significant first:
 *                                                             Cortex-M and x86 memory)
 *
 * Use shifts and masks only: no memcpy of the whole value, no pointer casts
 * like *(uint32_t *)buf (wrong order on one of the two CPUs, and a fault on
 * some CPUs when buf is not aligned to 4).
 */
#ifndef BYTE_ORDER_KATA_H
#define BYTE_ORDER_KATA_H

#include <stdint.h>

void     put_u16_be(uint8_t *buf, uint16_t value);
uint16_t get_u16_be(const uint8_t *buf);

void     put_u32_be(uint8_t *buf, uint32_t value);
uint32_t get_u32_be(const uint8_t *buf);

void     put_u32_le(uint8_t *buf, uint32_t value);
uint32_t get_u32_le(const uint8_t *buf);

#endif /* BYTE_ORDER_KATA_H */
