/*
 * Tests for kata 08 - firmware image check. Do not edit; fix exercise.c instead.
 *
 * make_image() builds a correct image with any field you choose, so each test
 * can break exactly one thing.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "fw_image.h"

#define BOARD_HW_ID      0x0A02u
#define RUNNING_VERSION  0x00010200u      /* 1.2.0 */
#define NEW_VERSION      0x00010300u      /* 1.3.0 */
#define PAYLOAD_LEN      40u
#define IMAGE_MAX        (FW_HEADER_SIZE + PAYLOAD_LEN + 8u)

static const char *result_name(fw_result_t result)
{
    switch (result) {
    case FW_OK:                 return "FW_OK";
    case FW_ERR_TOO_SHORT:      return "FW_ERR_TOO_SHORT";
    case FW_ERR_MAGIC:          return "FW_ERR_MAGIC";
    case FW_ERR_HEADER_VERSION: return "FW_ERR_HEADER_VERSION";
    case FW_ERR_HEADER_CRC:     return "FW_ERR_HEADER_CRC";
    case FW_ERR_WRONG_HW:       return "FW_ERR_WRONG_HW";
    case FW_ERR_LENGTH:         return "FW_ERR_LENGTH";
    case FW_ERR_PAYLOAD_CRC:    return "FW_ERR_PAYLOAD_CRC";
    case FW_ERR_DOWNGRADE:      return "FW_ERR_DOWNGRADE";
    default:                    return "(unknown value)";
    }
}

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

/* Field values used by make_image(). Start from good_fields() and change one. */
typedef struct {
    uint16_t header_version;
    uint16_t hw_id;
    uint32_t fw_version;
    uint32_t payload_len_in_header;
} fields_t;

static fields_t good_fields(void)
{
    fields_t f;

    f.header_version = FW_HEADER_VERSION;
    f.hw_id = BOARD_HW_ID;
    f.fw_version = NEW_VERSION;
    f.payload_len_in_header = PAYLOAD_LEN;
    return f;
}

/* Build header + PAYLOAD_LEN payload bytes with correct CRCs. Returns the length. */
static size_t make_image(uint8_t *image, fields_t f)
{
    size_t i;
    uint32_t payload_crc;
    uint32_t header_crc;

    memset(image, 0, IMAGE_MAX);
    for (i = 0; i < PAYLOAD_LEN; i++) {
        image[FW_HEADER_SIZE + i] = (uint8_t)(0x80u + i * 7u);   /* has bytes >= 0x80 */
    }
    payload_crc = crc32_ieee(&image[FW_HEADER_SIZE], PAYLOAD_LEN);

    image[0] = 'M';
    image[1] = 'Z';
    image[2] = 'F';
    image[3] = 'W';
    write_u16_le(&image[4], f.header_version);
    write_u16_le(&image[6], f.hw_id);
    write_u32_le(&image[8], f.fw_version);
    write_u32_le(&image[12], f.payload_len_in_header);
    write_u32_le(&image[16], payload_crc);
    header_crc = crc32_ieee(image, FW_HEADER_CRC_LEN);
    write_u32_le(&image[20], header_crc);

    return FW_HEADER_SIZE + PAYLOAD_LEN;
}

static void expect(const char *what, fw_result_t expected, fw_result_t actual)
{
    char name[160];

    snprintf(name, sizeof(name), "%s -> %s (got %s)", what, result_name(expected), result_name(actual));
    check_int(name, (long)expected, (long)actual);
}

static void test_good_image(void)
{
    uint8_t image[IMAGE_MAX];
    size_t len = make_image(image, good_fields());
    fw_header_t header;
    fw_result_t result;

    check_section("a correct image, and the parsed header fields");
    memset(&header, 0, sizeof(header));
    result = fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header);
    expect("good image", FW_OK, result);
    check_int("header.header_version", FW_HEADER_VERSION, (long)header.header_version);
    check_u16("header.hw_id (little-endian 02 0A)", BOARD_HW_ID, header.hw_id);
    check_u32("header.fw_version", NEW_VERSION, header.fw_version);
    check_u32("header.payload_len", PAYLOAD_LEN, header.payload_len);
    check_u32("header.payload_crc", crc32_ieee(&image[FW_HEADER_SIZE], PAYLOAD_LEN), header.payload_crc);

    result = fw_check_image(image, len, BOARD_HW_ID, NEW_VERSION, &header);
    expect("same version as running (re-install)", FW_OK, result);
}

static void test_short_and_magic(void)
{
    uint8_t image[IMAGE_MAX];
    size_t len = make_image(image, good_fields());
    fw_header_t header;

    check_section("too short, bad magic");
    expect("image_len 0", FW_ERR_TOO_SHORT, fw_check_image(image, 0, BOARD_HW_ID, RUNNING_VERSION, &header));
    expect("image_len 23 (header minus 1)", FW_ERR_TOO_SHORT,
           fw_check_image(image, FW_HEADER_SIZE - 1u, BOARD_HW_ID, RUNNING_VERSION, &header));

    image[3] = 'X';
    expect("magic MZFX", FW_ERR_MAGIC, fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));
}

static void test_header_checks(void)
{
    uint8_t image[IMAGE_MAX];
    size_t len;
    fields_t f;
    fw_header_t header;

    check_section("header version, header CRC, hardware id");

    f = good_fields();
    f.header_version = 2;
    len = make_image(image, f);
    expect("header_version 2 (CRC correct)", FW_ERR_HEADER_VERSION,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));

    len = make_image(image, good_fields());
    image[9] = (uint8_t)(image[9] ^ 0x01u);     /* fw_version changed, CRC not updated */
    expect("fw_version byte changed after signing", FW_ERR_HEADER_CRC,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));

    f = good_fields();
    f.hw_id = 0x0A03;
    len = make_image(image, f);
    expect("image for another board (hw_id 0x0A03)", FW_ERR_WRONG_HW,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));
}

static void test_length(void)
{
    uint8_t image[IMAGE_MAX];
    size_t len;
    fields_t f;
    fw_header_t header;

    check_section("payload length");

    len = make_image(image, good_fields());
    expect("last payload byte missing (download cut short)", FW_ERR_LENGTH,
           fw_check_image(image, len - 1u, BOARD_HW_ID, RUNNING_VERSION, &header));
    expect("one extra byte after the payload", FW_ERR_LENGTH,
           fw_check_image(image, len + 1u, BOARD_HW_ID, RUNNING_VERSION, &header));
    expect("header only, payload_len says 40", FW_ERR_LENGTH,
           fw_check_image(image, FW_HEADER_SIZE, BOARD_HW_ID, RUNNING_VERSION, &header));

    f = good_fields();
    f.payload_len_in_header = 0xFFFFFFF0u;      /* "signed" but absurd */
    len = make_image(image, f);
    expect("payload_len 0xFFFFFFF0 with a valid header CRC", FW_ERR_LENGTH,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));
}

static void test_payload_and_version(void)
{
    uint8_t image[IMAGE_MAX];
    size_t len;
    fields_t f;
    fw_header_t header;

    check_section("payload CRC, downgrade");

    len = make_image(image, good_fields());
    image[FW_HEADER_SIZE + 17u] = (uint8_t)(image[FW_HEADER_SIZE + 17u] ^ 0x40u);
    expect("one payload bit flipped", FW_ERR_PAYLOAD_CRC,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));

    f = good_fields();
    f.fw_version = 0x000101FFu;     /* 1.1.255 < 1.2.0 */
    len = make_image(image, f);
    expect("older version 1.1.255 while 1.2.0 runs", FW_ERR_DOWNGRADE,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));
}

static void test_check_order(void)
{
    uint8_t image[IMAGE_MAX];
    size_t len;
    fields_t f;
    fw_header_t header;

    check_section("check order: the first failing check is reported");

    f = good_fields();
    f.hw_id = 0x0BAD;
    f.fw_version = 1;
    len = make_image(image, f);
    image[FW_HEADER_SIZE] = (uint8_t)(image[FW_HEADER_SIZE] ^ 0xFFu);
    expect("wrong hw + bad payload + downgrade", FW_ERR_WRONG_HW,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));

    len = make_image(image, good_fields());
    image[6] = 0x55;                 /* hw_id corrupted: header CRC fails first */
    expect("corrupted hw_id byte: header CRC is checked before hw_id", FW_ERR_HEADER_CRC,
           fw_check_image(image, len, BOARD_HW_ID, RUNNING_VERSION, &header));
}

/* Build two slots and check the bootloader's choice. */
static void expect_slot(const char *what, fw_slot_t a, fw_slot_t b, int active, int expected)
{
    fw_slot_t slots[2];
    char name[160];
    int actual;

    slots[0] = a;
    slots[1] = b;
    actual = fw_choose_boot_slot(slots, active);
    snprintf(name, sizeof(name), "%s (active %d)", what, active);
    check_int(name, expected, actual);
}

static fw_slot_t slot(bool valid, bool confirmed, uint8_t attempts)
{
    fw_slot_t s;

    s.valid = valid;
    s.confirmed = confirmed;
    s.boot_attempts = attempts;
    return s;
}

static void test_boot_slot(void)
{
    fw_slot_t good = slot(true, true, 0);
    fw_slot_t fresh = slot(true, false, 0);
    fw_slot_t trying = slot(true, false, 2);
    fw_slot_t failed = slot(true, false, 3);
    fw_slot_t empty = slot(false, false, 0);
    fw_slot_t invalid_but_confirmed = slot(false, true, 0);

    check_section("A/B boot slot choice");
    expect_slot("normal boot, both confirmed", good, good, 0, 0);
    expect_slot("normal boot from B", good, good, 1, 1);
    expect_slot("new image in B, first boot", good, fresh, 1, 1);
    expect_slot("new image in B, 2 attempts so far", good, trying, 1, 1);
    expect_slot("new image in B never confirmed after 3 tries -> roll back to A", good, failed, 1, 0);
    expect_slot("active slot erased -> other confirmed slot", empty, good, 0, 1);
    expect_slot("other slot only unconfirmed -> nothing safe", failed, fresh, 0, -1);
    expect_slot("both empty", empty, empty, 0, -1);
    expect_slot("'confirmed' flag on an invalid slot is ignored", failed, invalid_but_confirmed, 0, -1);
}

int main(void)
{
    printf("Kata 08 - firmware image check\n");
    test_good_image();
    test_short_and_magic();
    test_header_checks();
    test_length();
    test_payload_and_version();
    test_check_order();
    test_boot_slot();
    return check_summary();
}
