/*
 * Laptop tests for project 11: the image wrapping (host/wrap.c) and your
 * boot_check_slot() (Part 1 of exercise.c). Do not edit; fix exercise.c.
 *
 * A slot is a SLOT_SIZE buffer filled with 0xFF, like erased flash. Each
 * test builds a correct image in it, then breaks exactly one thing. The
 * buffer comes from malloc(), so AddressSanitizer stops the test if your
 * code reads past the end of the slot.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bootloader.h"
#include "check.h"
#include "wrap.h"

#define APP_LEN   3000u                 /* a small fake app */
#define VERSION   0x00010100u           /* 1.1.0 */

static const char *result_name(boot_result_t result)
{
    switch (result) {
    case BOOT_OK:                 return "BOOT_OK";
    case BOOT_EMPTY:              return "BOOT_EMPTY";
    case BOOT_ERR_MAGIC:          return "BOOT_ERR_MAGIC";
    case BOOT_ERR_HEADER_VERSION: return "BOOT_ERR_HEADER_VERSION";
    case BOOT_ERR_HEADER_CRC:     return "BOOT_ERR_HEADER_CRC";
    case BOOT_ERR_WRONG_HW:       return "BOOT_ERR_WRONG_HW";
    case BOOT_ERR_LENGTH:         return "BOOT_ERR_LENGTH";
    case BOOT_ERR_PAYLOAD_CRC:    return "BOOT_ERR_PAYLOAD_CRC";
    case BOOT_ERR_VECTORS:        return "BOOT_ERR_VECTORS";
    default:                      return "(unknown value)";
    }
}

static void write_u32_le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static uint32_t read_u32_le(const uint8_t *p)
{
    return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[0];
}

static uint8_t *g_slot;                 /* SLOT_SIZE bytes from malloc() */
static uint8_t g_app[SLOT_SIZE];

/* A fake app linked for slot_addr: SP at the top of DTCM, the reset
 * handler 0x200 bytes in, with the Thumb bit. Then code-like bytes. */
static void make_app(size_t app_len, uint32_t slot_addr)
{
    size_t i;

    for (i = 8; i < app_len; i++) {
        g_app[i] = (uint8_t)(0x80u + i * 7u);   /* has bytes >= 0x80 */
    }
    write_u32_le(&g_app[0], APP_RAM_END);
    write_u32_le(&g_app[4], (slot_addr + APP_VECTORS_OFFSET + 0x200u) | 1u);
}

/* Erase the slot, then write a correct image of app_len bytes into it. */
static size_t make_slot(size_t app_len, uint32_t slot_addr)
{
    memset(g_slot, 0xFF, SLOT_SIZE);
    make_app(app_len, slot_addr);
    return image_wrap(g_app, app_len, BOARD_HW_ID, VERSION, g_slot, SLOT_SIZE);
}

/* After changing a header field: sign the header again (header CRC). */
static void resign_header(void)
{
    write_u32_le(&g_slot[20], crc32_ieee(g_slot, FW_HEADER_CRC_LEN));
}

/* After changing the payload: new payload CRC, then new header CRC. A
 * "valid" image with bad content: only the vector checks can catch it. */
static void reseal(void)
{
    uint32_t payload_len = read_u32_le(&g_slot[12]);

    write_u32_le(&g_slot[16], crc32_ieee(g_slot + FW_HEADER_SIZE, payload_len));
    resign_header();
}

static boot_result_t check_at(uint32_t slot_addr)
{
    fw_header_t header;

    memset(&header, 0, sizeof(header));
    return boot_check_slot(g_slot, slot_addr, SLOT_SIZE, BOARD_HW_ID, &header);
}

static void expect(const char *what, boot_result_t expected, boot_result_t actual)
{
    char name[200];

    snprintf(name, sizeof(name), "%s -> %s (got %s)", what, result_name(expected), result_name(actual));
    check_int(name, (long)expected, (long)actual);
}

static void test_wrap(void)
{
    static uint8_t small[APP_VECTORS_OFFSET + 10u];
    size_t len = make_slot(APP_LEN, SLOT_A_ADDR);
    uint32_t payload_len = (uint32_t)(len - FW_HEADER_SIZE);
    static const uint8_t magic[4] = { 'M', 'Z', 'F', 'W' };
    static const uint8_t version_bytes[4] = { 0x00, 0x01, 0x01, 0x00 };
    static const uint8_t hw_bytes[2] = { 0x35, 0x07 };
    size_t i;
    bool padding_ok = true;

    check_section("mkimage's wrapping (host/wrap.c): kata 08's layout");
    check_int("image length = 0x400 + app length", (long)(APP_VECTORS_OFFSET + APP_LEN), (long)len);
    check_bytes("magic MZFW", magic, g_slot, 4);
    check_u8("header_version 1 (byte 4)", FW_HEADER_VERSION, g_slot[4]);
    check_bytes("hw_id 0x0735, little-endian 35 07", hw_bytes, &g_slot[6], 2);
    check_bytes("fw_version 1.1.0, little-endian 00 01 01 00", version_bytes, &g_slot[8], 4);
    check_u32("payload_len = everything after the 24-byte header", payload_len, read_u32_le(&g_slot[12]));
    check_u32("payload_crc = CRC-32 of the payload", crc32_ieee(g_slot + FW_HEADER_SIZE, payload_len),
              read_u32_le(&g_slot[16]));
    check_u32("header_crc = CRC-32 of bytes 0..19", crc32_ieee(g_slot, FW_HEADER_CRC_LEN),
              read_u32_le(&g_slot[20]));
    for (i = FW_HEADER_SIZE; i < APP_VECTORS_OFFSET; i++) {
        padding_ok = padding_ok && (g_slot[i] == 0xFFu);
    }
    check_true("bytes 0x18..0x3FF are 0xFF padding", padding_ok);
    check_bytes("the app starts at 0x400, unchanged", g_app, g_slot + APP_VECTORS_OFFSET, APP_LEN);
    check_u8("the slot after the image is still erased", 0xFFu, g_slot[len]);
    check_int("an output buffer too small -> 0", 0,
              (long)image_wrap(g_app, 11u, BOARD_HW_ID, VERSION, small, sizeof(small)));
}

static void test_good(void)
{
    fw_header_t header;
    size_t len;
    boot_result_t result;

    check_section("good images");
    make_slot(APP_LEN, SLOT_A_ADDR);
    memset(&header, 0, sizeof(header));
    result = boot_check_slot(g_slot, SLOT_A_ADDR, SLOT_SIZE, BOARD_HW_ID, &header);
    expect("image for slot A, in slot A", BOOT_OK, result);
    check_u32("header.fw_version", VERSION, header.fw_version);
    check_u16("header.hw_id", BOARD_HW_ID, header.hw_id);
    check_u32("header.payload_len", APP_VECTORS_OFFSET - FW_HEADER_SIZE + APP_LEN, header.payload_len);

    make_slot(APP_LEN, SLOT_B_ADDR);
    expect("image for slot B, in slot B", BOOT_OK, check_at(SLOT_B_ADDR));

    len = make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[len + 100u] = 0x00u;
    expect("a byte changed AFTER the image (not in the CRC)", BOOT_OK, check_at(SLOT_A_ADDR));

    make_slot(SLOT_SIZE - APP_VECTORS_OFFSET, SLOT_A_ADDR);
    expect("an image that fills the slot to the last byte", BOOT_OK, check_at(SLOT_A_ADDR));

    make_slot(8u, SLOT_A_ADDR);
    write_u32_le(&g_slot[APP_VECTORS_OFFSET + 4u], (SLOT_A_ADDR + APP_VECTORS_OFFSET + 6u) | 1u);
    reseal();
    expect("the smallest image: SP and reset vector only", BOOT_OK, check_at(SLOT_A_ADDR));
}

static void test_header(void)
{
    check_section("empty slot, magic, header version, header CRC, hw_id");

    memset(g_slot, 0xFF, SLOT_SIZE);
    expect("erased slot (all 0xFF)", BOOT_EMPTY, check_at(SLOT_A_ADDR));

    memset(g_slot, 0x00, SLOT_SIZE);
    expect("slot full of zeros (not erased: something else)", BOOT_ERR_MAGIC, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[3] = 'X';
    expect("magic MZFX", BOOT_ERR_MAGIC, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[4] = 2u;
    resign_header();
    expect("header_version 2 (header CRC correct)", BOOT_ERR_HEADER_VERSION, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[9] ^= 0x01u;
    expect("fw_version changed after signing", BOOT_ERR_HEADER_CRC, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[6] ^= 0x01u;
    expect("hw_id changed after signing: the CRC comes first", BOOT_ERR_HEADER_CRC, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[6] = 0x36u;
    resign_header();
    expect("image for another board (hw_id 0x0736)", BOOT_ERR_WRONG_HW, check_at(SLOT_A_ADDR));
}

static void test_length(void)
{
    check_section("payload_len: checked before the CRC reads that many bytes");

    make_slot(APP_LEN, SLOT_A_ADDR);
    write_u32_le(&g_slot[12], 0xFFFFFFF0u);
    resign_header();
    expect("payload_len 0xFFFFFFF0 with a valid header CRC", BOOT_ERR_LENGTH, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    write_u32_le(&g_slot[12], SLOT_SIZE - FW_HEADER_SIZE + 1u);
    resign_header();
    expect("payload_len one byte bigger than the slot", BOOT_ERR_LENGTH, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    write_u32_le(&g_slot[12], APP_MIN_PAYLOAD - 1u);
    resign_header();
    expect("payload_len too short to hold SP and reset vector", BOOT_ERR_LENGTH, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    write_u32_le(&g_slot[12], 0u);
    resign_header();
    expect("payload_len 0", BOOT_ERR_LENGTH, check_at(SLOT_A_ADDR));
}

static void test_payload(void)
{
    size_t len;

    check_section("payload CRC");

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[APP_VECTORS_OFFSET + APP_LEN / 2u] ^= 0x01u;
    expect("one bit flipped in the app (mkimage --corrupt)", BOOT_ERR_PAYLOAD_CRC, check_at(SLOT_A_ADDR));

    make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[FW_HEADER_SIZE] = 0x00u;
    expect("first payload byte (padding) changed", BOOT_ERR_PAYLOAD_CRC, check_at(SLOT_A_ADDR));

    len = make_slot(APP_LEN, SLOT_A_ADDR);
    g_slot[len - 1u] ^= 0x80u;
    expect("last payload byte changed", BOOT_ERR_PAYLOAD_CRC, check_at(SLOT_A_ADDR));
}

/* Put new vector words into a correct image, and make the CRCs match again. */
static boot_result_t check_vectors(uint32_t sp, uint32_t reset)
{
    make_slot(APP_LEN, SLOT_A_ADDR);
    write_u32_le(&g_slot[APP_VECTORS_OFFSET], sp);
    write_u32_le(&g_slot[APP_VECTORS_OFFSET + 4u], reset);
    reseal();
    return check_at(SLOT_A_ADDR);
}

static void test_vectors(void)
{
    uint32_t vectors = SLOT_A_ADDR + APP_VECTORS_OFFSET;
    uint32_t image_end = SLOT_A_ADDR + APP_VECTORS_OFFSET + APP_LEN;
    uint32_t good_reset = (vectors + 0x200u) | 1u;

    check_section("the vector table: CRCs correct, but would the CPU survive it?");

    expect("SP = top of DTCM (0x20020000)", BOOT_OK, check_vectors(APP_RAM_END, good_reset));
    expect("SP = 0x20000000 (an empty stack at the bottom: nothing to push into)", BOOT_ERR_VECTORS,
           check_vectors(APP_RAM_START, good_reset));
    expect("SP = 0x20020004 (past the end of DTCM)", BOOT_ERR_VECTORS,
           check_vectors(APP_RAM_END + 4u, good_reset));
    expect("SP = 0x24000000 (AXI SRAM, not this kit's stack RAM)", BOOT_ERR_VECTORS,
           check_vectors(0x24000000u, good_reset));
    expect("SP = 0xFFFFFFFF", BOOT_ERR_VECTORS, check_vectors(0xFFFFFFFFu, good_reset));

    expect("reset vector without the Thumb bit (even)", BOOT_ERR_VECTORS,
           check_vectors(APP_RAM_END, good_reset & ~1u));
    expect("reset vector into slot B (app linked for the other slot)", BOOT_ERR_VECTORS,
           check_vectors(APP_RAM_END, (SLOT_B_ADDR + APP_VECTORS_OFFSET + 0x200u) | 1u));
    expect("reset vector into the header", BOOT_ERR_VECTORS, check_vectors(APP_RAM_END, (SLOT_A_ADDR + 0x10u) | 1u));
    expect("reset vector at the last 2 bytes of the image", BOOT_OK,
           check_vectors(APP_RAM_END, (image_end - 2u) | 1u));
    expect("reset vector just past the end of the image", BOOT_ERR_VECTORS,
           check_vectors(APP_RAM_END, image_end | 1u));

    make_slot(APP_LEN, SLOT_B_ADDR);
    expect("a correct image for slot B, written into slot A", BOOT_ERR_VECTORS, check_at(SLOT_A_ADDR));
}

int main(void)
{
    g_slot = malloc(SLOT_SIZE);
    if (g_slot == NULL) {
        return 1;
    }

    test_wrap();
    test_good();
    test_header();
    test_length();
    test_payload();
    test_vectors();

    free(g_slot);
    return check_summary();
}
