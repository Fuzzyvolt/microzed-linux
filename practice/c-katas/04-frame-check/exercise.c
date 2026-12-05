/*
 * Kata 04 - frame check. Your code goes here.
 * Read frame.h (the frame picture and the size_t trap) and README.md.
 */
#include <string.h>

#include "frame.h"

bool frame_is_valid(const uint8_t *frame, size_t len)
{
    /* TODO:
     *   1. Reject frames too short to hold a CRC. Do this BEFORE any "len - 2".
     *   2. payload_len = len - 2   (safe now)
     *   3. received CRC: high byte at frame[payload_len], low byte after it.
     *      Widen to uint16_t before shifting (kata 02).
     *   4. computed CRC: crc16_ccitt_false(frame, payload_len)
     *   5. return whether they are equal
     */
    (void)frame;
    (void)len;
    return false;
}

size_t frame_build(uint8_t *out, size_t out_size,
                   const uint8_t *payload, size_t payload_len)
{
    /* TODO:
     *   1. Check it fits. Write the test so it cannot wrap:
     *        payload_len + 2 > out_size   can overflow if payload_len is huge;
     *        out_size < 2 || payload_len > out_size - 2   cannot.
     *   2. memcpy the payload, compute its CRC, append high then low byte.
     *   3. return payload_len + 2
     */
    (void)out;
    (void)out_size;
    (void)payload;
    (void)payload_len;
    return 0;
}
