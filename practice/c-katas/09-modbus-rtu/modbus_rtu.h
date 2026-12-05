/*
 * modbus_rtu.h - the master (client) side of Modbus RTU function 0x03,
 * "Read Holding Registers". Do not change this file; write exercise.c.
 *
 * Modbus RTU frame on RS-485:  [ slave address ][ function ][ data ... ][ CRC lo ][ CRC hi ]
 *
 *   - register values and addresses inside the data are BIG-endian (hi, lo)
 *   - the CRC at the end is sent LOW byte first (the opposite!)
 *   - CRC-16/MODBUS: init 0xFFFF, reflected poly 0xA001, no final XOR,
 *     check value of "123456789" = 0x4B37. Per byte:
 *         crc ^= byte
 *         8 times: if bit 0 is set, crc = (crc >> 1) ^ 0xA001, else crc = crc >> 1
 *
 * Request (always 8 bytes), example from the Modbus spec: read 3 registers
 * starting at register 0x006B from slave 0x11:
 *
 *     11  03  00 6B  00 03  76 87
 *     |   |   start  count  CRC 0x8776, low byte first
 *     |   function 3
 *     slave 17
 *
 * Normal reply: slave, function, byte count (= 2 x count), the registers, CRC:
 *
 *     11  03  06  AE 41  56 52  43 40  49 AD
 *                 reg0   reg1   reg2   CRC 0xAD49
 *
 * Exception reply (the slave understood but refuses): function | 0x80, a code:
 *
 *     11  83  02  C1 34          code 2 = "illegal data address"
 */
#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include <stddef.h>
#include <stdint.h>

#define MB_FUNC_READ_HOLDING   0x03u
#define MB_EXCEPTION_FLAG      0x80u
#define MB_REQUEST_LEN         8u
#define MB_MAX_READ_COUNT      125u   /* 125 x 2 bytes + 5 = 255: fits the 256-byte RTU frame */
#define MB_MIN_SLAVE           1u     /* 0 is broadcast: no reply, so never for a read */
#define MB_MAX_SLAVE           247u

typedef enum {
    MB_OK = 0,
    MB_ERR_TOO_SHORT,        /* fewer than 5 bytes: not even an exception reply */
    MB_ERR_CRC,
    MB_ERR_WRONG_SLAVE,      /* reply from another address */
    MB_ERR_EXCEPTION,        /* slave sent an exception; code in *exception_code */
    MB_ERR_WRONG_FUNCTION,
    MB_ERR_BYTE_COUNT        /* byte count field or frame length does not match */
} mb_result_t;

/* CRC-16/MODBUS of 'len' bytes. */
uint16_t crc16_modbus(const uint8_t *data, size_t len);

/*
 * Build the 8-byte request into 'out'. Returns MB_REQUEST_LEN, or 0 if
 * out_size < 8, slave is not 1..247, or count is not 1..125.
 */
size_t modbus_build_read_holding(uint8_t *out, size_t out_size,
                                 uint8_t slave, uint16_t start, uint16_t count);

/*
 * Check a reply and copy the 'count' register values into regs[].
 * Checks, in this order:
 *   1. len >= 5                                   else MB_ERR_TOO_SHORT
 *   2. CRC of the first len-2 bytes == last two   else MB_ERR_CRC
 *      bytes (low byte first)
 *   3. frame[0] == slave                          else MB_ERR_WRONG_SLAVE
 *   4. frame[1] == 0x83: *exception_code = frame[2], return MB_ERR_EXCEPTION
 *   5. frame[1] == 0x03                           else MB_ERR_WRONG_FUNCTION
 *   6. frame[2] == 2 * count and len == 5 + frame[2]   else MB_ERR_BYTE_COUNT
 *   7. regs[i] = big-endian value at frame[3 + 2*i]
 * regs[] is written only when the result is MB_OK.
 */
mb_result_t modbus_parse_read_holding(const uint8_t *frame, size_t len,
                                      uint8_t slave, uint16_t count,
                                      uint16_t *regs, uint8_t *exception_code);

#endif /* MODBUS_RTU_H */
