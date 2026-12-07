/*
 * wrap.c - build a slot image: kata 08's header, padding, the app. Given.
 */
#include <string.h>

#include "bootloader.h"
#include "wrap.h"

static void write_u16_le(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)(value >> 8);
}

static void write_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

size_t image_wrap(const uint8_t *app, size_t app_len, uint16_t hw_id, uint32_t fw_version,
                  uint8_t *out, size_t out_size)
{
    size_t image_len;
    size_t payload_len;

    if (out_size < APP_VECTORS_OFFSET || app_len > out_size - APP_VECTORS_OFFSET) {
        return 0;
    }
    image_len = APP_VECTORS_OFFSET + app_len;
    payload_len = image_len - FW_HEADER_SIZE;

    /* Payload first: 0xFF like erased flash, then the app at 0x400. */
    memset(out, 0xFF, APP_VECTORS_OFFSET);
    memcpy(out + APP_VECTORS_OFFSET, app, app_len);

    /* The header, field by field, little-endian (fw_image.h). */
    out[0] = 'M';
    out[1] = 'Z';
    out[2] = 'F';
    out[3] = 'W';
    write_u16_le(&out[4], FW_HEADER_VERSION);
    write_u16_le(&out[6], hw_id);
    write_u32_le(&out[8], fw_version);
    write_u32_le(&out[12], (uint32_t)payload_len);
    write_u32_le(&out[16], crc32_ieee(out + FW_HEADER_SIZE, payload_len));
    write_u32_le(&out[20], crc32_ieee(out, FW_HEADER_CRC_LEN));   /* last: covers bytes 0..19 */

    return image_len;
}
