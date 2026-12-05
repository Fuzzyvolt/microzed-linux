/*
 * frame.h - check and build a framed message with a CRC at the end.
 * Do not change this file; write exercise.c.
 *
 *   frame:  [ payload byte 0 ] ... [ payload byte n-1 ] [ CRC high ] [ CRC low ]
 *            \______________ n bytes ______________/      \__ 2 bytes, big-endian _/
 *
 *   len     = n + 2 (total bytes received)
 *   CRC     = CRC-16/CCITT-FALSE of the payload only (crc16_given.c, already written)
 *   n = 0 is allowed: a 2-byte frame is only a CRC, and the CRC of nothing is 0xFFFF.
 *
 * The trap: len is a size_t (unsigned). If len is 0 or 1, "len - 2" is not
 * negative, it wraps to a huge number (18446744073709551614 on a 64-bit PC),
 * and the CRC loop reads far past the end of the buffer.
 */
#ifndef FRAME_H
#define FRAME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FRAME_CRC_LEN 2u

/* Given (crc16_given.c): CRC-16/CCITT-FALSE, init 0xFFFF, poly 0x1021. */
uint16_t crc16_ccitt_false(const uint8_t *data, size_t len);

/*
 * Return true if 'frame' (len bytes) is at least 2 bytes long and its last two
 * bytes are the big-endian CRC of the bytes before them.
 */
bool frame_is_valid(const uint8_t *frame, size_t len);

/*
 * Build a frame: copy the payload into 'out' and append its CRC (high byte first).
 * Return the frame length (payload_len + 2), or 0 if it does not fit in
 * out_size bytes (then 'out' may be left untouched).
 */
size_t frame_build(uint8_t *out, size_t out_size,
                   const uint8_t *payload, size_t payload_len);

#endif /* FRAME_H */
