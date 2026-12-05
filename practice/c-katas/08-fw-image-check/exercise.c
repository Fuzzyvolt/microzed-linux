/*
 * Kata 08 - firmware image check and A/B slot choice. Your code goes here.
 * Read fw_image.h (layout, check order, A/B picture) and README.md first.
 */
#include "fw_image.h"

/* Little-endian readers. Write these first (kata 02, but low byte first). */
static uint16_t read_u16_le(const uint8_t *p)
{
    /* TODO */
    (void)p;
    return 0;
}

static uint32_t read_u32_le(const uint8_t *p)
{
    /* TODO: widen each byte to uint32_t before shifting */
    (void)p;
    return 0;
}

fw_result_t fw_check_image(const uint8_t *image, size_t image_len,
                           uint16_t board_hw_id, uint32_t running_version,
                           fw_header_t *header)
{
    /* TODO: the 8 checks of fw_image.h, in that order, one if per check.
     *
     *   1. too short?  (before reading ANY header byte)
     *   2. magic: compare image[0..3] with 'M' 'Z' 'F' 'W'
     *   3. parse the fields into *header (offsets in fw_image.h), check header_version
     *   4. header_crc == crc32_ieee(image, FW_HEADER_CRC_LEN)?
     *   5. hw_id
     *   6. length: compare payload_len with image_len - FW_HEADER_SIZE (safe:
     *      check 1 passed). Don't compute FW_HEADER_SIZE + payload_len: on a
     *      32-bit CPU that sum wraps for a huge payload_len.
     *   7. payload_crc over the payload (it starts at image + FW_HEADER_SIZE)
     *   8. downgrade
     */
    (void)image;
    (void)image_len;
    (void)board_hw_id;
    (void)running_version;
    (void)header;
    (void)read_u16_le;     /* remove these two lines once the readers are used */
    (void)read_u32_le;
    return FW_ERR_TOO_SHORT;
}

int fw_choose_boot_slot(const fw_slot_t slots[2], int active)
{
    /* TODO: the three rules in fw_image.h. A small helper such as
     *       "static bool slot_is_bootable(const fw_slot_t *slot)" keeps it readable.
     *       The other slot is 1 - active. */
    (void)slots;
    (void)active;
    return -1;
}
