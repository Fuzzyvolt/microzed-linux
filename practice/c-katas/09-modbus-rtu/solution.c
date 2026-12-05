/*
 * Kata 09 - Modbus RTU, function 0x03. Model solution.
 */
#include <stdbool.h>

#include "modbus_rtu.h"

#define MB_CRC_POLY_REFL      0xA001u
#define MB_CRC_LEN            2u
#define MB_MIN_REPLY_LEN      5u     /* slave + function + 1 byte + CRC */
#define MB_REPLY_OVERHEAD     5u     /* slave + function + byte count + CRC */

uint16_t crc16_modbus(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    size_t i;
    int bit;

    for (i = 0; i < len; i++) {
        crc = (uint16_t)(crc ^ (uint16_t)data[i]);

        for (bit = 0; bit < 8; bit++) {
            uint16_t low_bit_set = (uint16_t)(crc & 1u);
            crc = (uint16_t)(crc >> 1);
            if (low_bit_set != 0u) {
                crc = (uint16_t)(crc ^ MB_CRC_POLY_REFL);
            }
        }
    }
    return crc;
}

static bool slave_is_valid(uint8_t slave)
{
    if (slave < MB_MIN_SLAVE) {
        return false;
    }
    if (slave > MB_MAX_SLAVE) {
        return false;
    }
    return true;
}

size_t modbus_build_read_holding(uint8_t *out, size_t out_size,
                                 uint8_t slave, uint16_t start, uint16_t count)
{
    uint16_t crc;

    if (out_size < MB_REQUEST_LEN) {
        return 0;
    }
    if (!slave_is_valid(slave)) {
        return 0;
    }
    if (count == 0u || count > MB_MAX_READ_COUNT) {
        return 0;
    }

    out[0] = slave;
    out[1] = MB_FUNC_READ_HOLDING;
    out[2] = (uint8_t)(start >> 8);        /* data: big-endian */
    out[3] = (uint8_t)(start & 0xFFu);
    out[4] = (uint8_t)(count >> 8);
    out[5] = (uint8_t)(count & 0xFFu);

    crc = crc16_modbus(out, 6);
    out[6] = (uint8_t)(crc & 0xFFu);       /* CRC: LOW byte first */
    out[7] = (uint8_t)(crc >> 8);

    return MB_REQUEST_LEN;
}

mb_result_t modbus_parse_read_holding(const uint8_t *frame, size_t len,
                                      uint8_t slave, uint16_t count,
                                      uint16_t *regs, uint8_t *exception_code)
{
    size_t crc_offset;
    uint16_t received_crc;
    uint16_t computed_crc;
    uint8_t function;
    size_t byte_count;
    size_t expected_byte_count;
    size_t i;

    /* 1. */
    if (len < MB_MIN_REPLY_LEN) {
        return MB_ERR_TOO_SHORT;
    }

    /* 2. CRC first: until it passes, every other byte could be noise. */
    crc_offset = len - MB_CRC_LEN;
    received_crc = (uint16_t)((uint16_t)frame[crc_offset] |
                              (uint16_t)((uint16_t)frame[crc_offset + 1u] << 8));
    computed_crc = crc16_modbus(frame, crc_offset);
    if (received_crc != computed_crc) {
        return MB_ERR_CRC;
    }

    /* 3. */
    if (frame[0] != slave) {
        return MB_ERR_WRONG_SLAVE;
    }

    /* 4. */
    function = frame[1];
    if (function == (MB_FUNC_READ_HOLDING | MB_EXCEPTION_FLAG)) {
        *exception_code = frame[2];
        return MB_ERR_EXCEPTION;
    }

    /* 5. */
    if (function != MB_FUNC_READ_HOLDING) {
        return MB_ERR_WRONG_FUNCTION;
    }

    /* 6. The byte count must match what we asked for AND what we received. */
    byte_count = (size_t)frame[2];
    expected_byte_count = 2u * (size_t)count;
    if (byte_count != expected_byte_count) {
        return MB_ERR_BYTE_COUNT;
    }
    if (len != MB_REPLY_OVERHEAD + byte_count) {
        return MB_ERR_BYTE_COUNT;
    }

    /* 7. Only now is it safe to read byte_count data bytes. */
    for (i = 0; i < (size_t)count; i++) {
        size_t offset = 3u + 2u * i;
        uint16_t high = (uint16_t)frame[offset];
        uint16_t low = (uint16_t)frame[offset + 1u];
        regs[i] = (uint16_t)((high << 8) | low);
    }

    return MB_OK;
}
