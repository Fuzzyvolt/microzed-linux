/*
 * Kata 08 - firmware image check and A/B slot choice. Model solution.
 */
#include "fw_image.h"

/* Field offsets in the header (see the table in fw_image.h). */
#define OFFSET_MAGIC          0u
#define OFFSET_HEADER_VERSION 4u
#define OFFSET_HW_ID          6u
#define OFFSET_FW_VERSION     8u
#define OFFSET_PAYLOAD_LEN    12u
#define OFFSET_PAYLOAD_CRC    16u
#define OFFSET_HEADER_CRC     20u

static const uint8_t FW_MAGIC[4] = { 'M', 'Z', 'F', 'W' };

static uint16_t read_u16_le(const uint8_t *p)
{
    uint16_t low = (uint16_t)p[0];
    uint16_t high = (uint16_t)p[1];
    uint16_t value = (uint16_t)((high << 8) | low);

    return value;
}

static uint32_t read_u32_le(const uint8_t *p)
{
    uint32_t byte0 = (uint32_t)p[0];
    uint32_t byte1 = (uint32_t)p[1] << 8;
    uint32_t byte2 = (uint32_t)p[2] << 16;
    uint32_t byte3 = (uint32_t)p[3] << 24;
    uint32_t value = byte3 | byte2 | byte1 | byte0;

    return value;
}

static bool magic_matches(const uint8_t *image)
{
    size_t i;

    for (i = 0; i < sizeof(FW_MAGIC); i++) {
        if (image[OFFSET_MAGIC + i] != FW_MAGIC[i]) {
            return false;
        }
    }
    return true;
}

static void parse_header(const uint8_t *image, fw_header_t *header)
{
    header->header_version = read_u16_le(&image[OFFSET_HEADER_VERSION]);
    header->hw_id = read_u16_le(&image[OFFSET_HW_ID]);
    header->fw_version = read_u32_le(&image[OFFSET_FW_VERSION]);
    header->payload_len = read_u32_le(&image[OFFSET_PAYLOAD_LEN]);
    header->payload_crc = read_u32_le(&image[OFFSET_PAYLOAD_CRC]);
    header->header_crc = read_u32_le(&image[OFFSET_HEADER_CRC]);
}

fw_result_t fw_check_image(const uint8_t *image, size_t image_len,
                           uint16_t board_hw_id, uint32_t running_version,
                           fw_header_t *header)
{
    size_t bytes_after_header;
    const uint8_t *payload;
    uint32_t computed_crc;

    /* 1. Nothing may be read before we know the header is all there. */
    if (image_len < FW_HEADER_SIZE) {
        return FW_ERR_TOO_SHORT;
    }

    /* 2. */
    if (!magic_matches(image)) {
        return FW_ERR_MAGIC;
    }

    /* 3. */
    parse_header(image, header);
    if (header->header_version != FW_HEADER_VERSION) {
        return FW_ERR_HEADER_VERSION;
    }

    /* 4. Until this passes, hw_id and payload_len could be garbage. */
    computed_crc = crc32_ieee(image, FW_HEADER_CRC_LEN);
    if (computed_crc != header->header_crc) {
        return FW_ERR_HEADER_CRC;
    }

    /* 5. */
    if (header->hw_id != board_hw_id) {
        return FW_ERR_WRONG_HW;
    }

    /* 6. image_len >= FW_HEADER_SIZE (check 1), so this cannot wrap.
     *    Comparing this way also avoids FW_HEADER_SIZE + payload_len,
     *    which wraps on a 32-bit size_t when payload_len is near 4 GiB. */
    bytes_after_header = image_len - FW_HEADER_SIZE;
    if ((size_t)header->payload_len != bytes_after_header) {
        return FW_ERR_LENGTH;
    }

    /* 7. */
    payload = image + FW_HEADER_SIZE;
    computed_crc = crc32_ieee(payload, bytes_after_header);
    if (computed_crc != header->payload_crc) {
        return FW_ERR_PAYLOAD_CRC;
    }

    /* 8. Last: only a fully valid image is worth comparing versions. */
    if (header->fw_version < running_version) {
        return FW_ERR_DOWNGRADE;
    }

    return FW_OK;
}

static bool slot_is_bootable(const fw_slot_t *slot)
{
    if (!slot->valid) {
        return false;
    }
    if (slot->confirmed) {
        return true;
    }
    if (slot->boot_attempts < FW_MAX_BOOT_ATTEMPTS) {
        return true;        /* new image: still has tries left */
    }
    return false;           /* never confirmed: give up on it */
}

int fw_choose_boot_slot(const fw_slot_t slots[2], int active)
{
    int other = 1 - active;
    const fw_slot_t *active_slot = &slots[active];
    const fw_slot_t *other_slot = &slots[other];

    if (slot_is_bootable(active_slot)) {
        return active;
    }

    /* Roll back only to firmware that is known to work. */
    if (other_slot->valid && other_slot->confirmed) {
        return other;
    }

    return -1;
}
