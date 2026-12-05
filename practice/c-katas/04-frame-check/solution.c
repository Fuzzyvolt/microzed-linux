/*
 * Kata 04 - frame check. Model solution.
 */
#include <string.h>

#include "frame.h"

bool frame_is_valid(const uint8_t *frame, size_t len)
{
    size_t payload_len;
    uint16_t crc_high;
    uint16_t crc_low;
    uint16_t received_crc;
    uint16_t computed_crc;

    /* Check the length first: with len < 2, "len - 2" would wrap around. */
    if (len < FRAME_CRC_LEN) {
        return false;
    }

    payload_len = len - FRAME_CRC_LEN;

    crc_high = (uint16_t)frame[payload_len];
    crc_low = (uint16_t)frame[payload_len + 1u];
    received_crc = (uint16_t)((crc_high << 8) | crc_low);

    computed_crc = crc16_ccitt_false(frame, payload_len);

    if (received_crc == computed_crc) {
        return true;
    } else {
        return false;
    }
}

size_t frame_build(uint8_t *out, size_t out_size,
                   const uint8_t *payload, size_t payload_len)
{
    uint16_t crc;
    size_t frame_len;

    /* Written so nothing can wrap: out_size - 2 is only computed when out_size >= 2. */
    if (out_size < FRAME_CRC_LEN) {
        return 0;
    }
    if (payload_len > out_size - FRAME_CRC_LEN) {
        return 0;
    }

    if (payload_len > 0u) {
        memcpy(out, payload, payload_len);
    }

    crc = crc16_ccitt_false(payload, payload_len);
    out[payload_len] = (uint8_t)(crc >> 8);
    out[payload_len + 1u] = (uint8_t)(crc & 0xFFu);

    frame_len = payload_len + FRAME_CRC_LEN;
    return frame_len;
}
