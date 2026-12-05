/*
 * Kata 09 - Modbus RTU, function 0x03. Your code goes here.
 * Read modbus_rtu.h (frame pictures, byte orders, check order) and README.md.
 */
#include "modbus_rtu.h"

uint16_t crc16_modbus(const uint8_t *data, size_t len)
{
    /* TODO: like CRC-32 in kata 03 (reflected, shift RIGHT), but 16 bits:
     *       init 0xFFFF, XOR the byte into the LOW byte, poly 0xA001, no final XOR. */
    (void)data;
    (void)len;
    return 0;
}

size_t modbus_build_read_holding(uint8_t *out, size_t out_size,
                                 uint8_t slave, uint16_t start, uint16_t count)
{
    /* TODO:
     *   1. refuse (return 0) a too-small buffer, a bad slave, a bad count
     *   2. out[0] slave, out[1] 0x03, out[2..3] start (hi, lo), out[4..5] count (hi, lo)
     *   3. crc = crc16_modbus(out, 6); out[6] = LOW byte, out[7] = HIGH byte
     *   4. return MB_REQUEST_LEN
     */
    (void)out;
    (void)out_size;
    (void)slave;
    (void)start;
    (void)count;
    return 0;
}

mb_result_t modbus_parse_read_holding(const uint8_t *frame, size_t len,
                                      uint8_t slave, uint16_t count,
                                      uint16_t *regs, uint8_t *exception_code)
{
    /* TODO: the 7 steps in modbus_rtu.h, one if per step, in that order.
     *       Step 1 must come before any len - 2 (kata 04).
     *       Step 6: compute expected_byte_count = 2 * count as a size_t and
     *       compare; check len only after that. */
    (void)frame;
    (void)len;
    (void)slave;
    (void)count;
    (void)regs;
    (void)exception_code;
    return MB_ERR_TOO_SHORT;
}
