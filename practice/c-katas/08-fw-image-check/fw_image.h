/*
 * fw_image.h - check a firmware update image before writing it to flash,
 * and choose which A/B slot to boot. Do not change this file; write exercise.c.
 *
 * Image layout (all multi-byte fields LITTLE-endian):
 *
 *   offset size  field
 *    0     4     magic           the 4 ASCII bytes 'M' 'Z' 'F' 'W'
 *    4     2     header_version  must be FW_HEADER_VERSION (1)
 *    6     2     hw_id           must match the board this runs on
 *    8     4     fw_version      (major << 16) | (minor << 8) | patch
 *   12     4     payload_len     number of payload bytes after the header
 *   16     4     payload_crc     CRC-32 of the payload
 *   20     4     header_crc      CRC-32 of header bytes 0..19
 *   24     ...   payload         exactly payload_len bytes, then nothing
 *
 * Parse the fields byte by byte (kata 02). Don't memcpy the image into a
 * struct: struct padding and the CPU's byte order are not the file's.
 *
 * Checks, in this order (the first one that fails is the answer):
 *   1. image_len >= FW_HEADER_SIZE                  else FW_ERR_TOO_SHORT
 *   2. magic                                        else FW_ERR_MAGIC
 *   3. header_version                               else FW_ERR_HEADER_VERSION
 *   4. header_crc                                   else FW_ERR_HEADER_CRC
 *      (only now are the other header fields trusted)
 *   5. hw_id == board_hw_id                         else FW_ERR_WRONG_HW
 *   6. payload_len == image_len - FW_HEADER_SIZE    else FW_ERR_LENGTH
 *   7. payload_crc                                  else FW_ERR_PAYLOAD_CRC
 *   8. fw_version >= running_version                else FW_ERR_DOWNGRADE
 *      (re-installing the same version is allowed)
 *
 * A/B update, the usual way to make a field update safe:
 *
 *    slot A [ v1.2 running, confirmed ]     slot B [ v1.3 just written ]
 *    1. write the new image into the slot that is NOT running
 *    2. mark it active, reboot; the bootloader counts boot attempts
 *    3. the new firmware checks itself and sets "confirmed"
 *    4. if it never confirms after FW_MAX_BOOT_ATTEMPTS, the bootloader
 *       falls back to the other, confirmed slot (rollback)
 */
#ifndef FW_IMAGE_H
#define FW_IMAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FW_HEADER_SIZE       24u
#define FW_HEADER_CRC_LEN    20u     /* header_crc covers bytes 0..19 */
#define FW_HEADER_VERSION    1u
#define FW_MAX_BOOT_ATTEMPTS 3u

typedef enum {
    FW_OK = 0,
    FW_ERR_TOO_SHORT,
    FW_ERR_MAGIC,
    FW_ERR_HEADER_VERSION,
    FW_ERR_HEADER_CRC,
    FW_ERR_WRONG_HW,
    FW_ERR_LENGTH,
    FW_ERR_PAYLOAD_CRC,
    FW_ERR_DOWNGRADE
} fw_result_t;

/* The header fields, as numbers in the CPU's own byte order. */
typedef struct {
    uint16_t header_version;
    uint16_t hw_id;
    uint32_t fw_version;
    uint32_t payload_len;
    uint32_t payload_crc;
    uint32_t header_crc;
} fw_header_t;

/* Given (crc32_given.c): CRC-32 IEEE, your kata 03 answer. */
uint32_t crc32_ieee(const uint8_t *data, size_t len);

/*
 * Run checks 1 to 8 above. On FW_OK, *header holds the parsed fields.
 * On an error *header may be partly filled; don't rely on it.
 */
fw_result_t fw_check_image(const uint8_t *image, size_t image_len,
                           uint16_t board_hw_id, uint32_t running_version,
                           fw_header_t *header);

typedef struct {
    bool valid;              /* a complete, checked image is in the slot */
    bool confirmed;          /* that firmware booted and said "I am fine" */
    uint8_t boot_attempts;   /* boots tried since it was made active */
} fw_slot_t;

/*
 * Bootloader decision. 'active' is 0 or 1 (the slot marked active).
 *   - Boot the active slot if it is valid and (confirmed, or it has had
 *     fewer than FW_MAX_BOOT_ATTEMPTS attempts).
 *   - Otherwise boot the other slot if it is valid and confirmed (rollback).
 *   - Otherwise return -1: nothing safe to boot (stay in the bootloader,
 *     wait for a recovery image).
 */
int fw_choose_boot_slot(const fw_slot_t slots[2], int active);

#endif /* FW_IMAGE_H */
