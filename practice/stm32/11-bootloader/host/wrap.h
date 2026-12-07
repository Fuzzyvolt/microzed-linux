/*
 * wrap.h - put kata 08's header in front of an app's .bin. Given.
 * Runs on the laptop: host/mkimage.c and host/test.c use it.
 *
 *   app.bin (from objcopy)          slot image (written to the slot)
 *                                   +--------------------------+ 0x000
 *                                   | header, 24 bytes         |
 *                                   |  magic "MZFW", version 1,|
 *                                   |  hw_id, fw_version,      |
 *   +-------------------+           |  payload_len, payload_crc|
 *   | vector table      |           |  header_crc              |
 *   | code, .data       |  ------>  +--------------------------+ 0x018
 *   +-------------------+           | 0xFF padding             |  payload:
 *                                   +--------------------------+ 0x400  from 0x018
 *                                   | app.bin                  |  to the end
 *                                   +--------------------------+
 */
#ifndef WRAP_H
#define WRAP_H

#include <stddef.h>
#include <stdint.h>

/*
 * Write the slot image for app[0..app_len) into out. Returns its length,
 * APP_VECTORS_OFFSET + app_len, or 0 if out_size is too small.
 */
size_t image_wrap(const uint8_t *app, size_t app_len, uint16_t hw_id, uint32_t fw_version,
                  uint8_t *out, size_t out_size);

#endif /* WRAP_H */
