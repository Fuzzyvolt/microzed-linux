/*
 * Tests for kata 04 - frame check. Do not edit; fix exercise.c instead.
 *
 * If the program stops with a crash or a sanitizer report right after a
 * "== ..." heading, the bug is in the case named by that heading (most
 * likely a "len - 2" computed before checking len).
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "frame.h"

/* "123456789" followed by its CRC-16/CCITT-FALSE 0x29B1, high byte first. */
static const uint8_t GOOD_FRAME[11] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', 0x29, 0xB1 };

static void test_too_short(void)
{
    const uint8_t one_byte[1] = { 0xFF };

    check_section("frames too short to hold a CRC (len 0 and 1)");
    check_false("frame_is_valid(len = 0)", frame_is_valid(one_byte, 0));
    check_false("frame_is_valid(len = 1)", frame_is_valid(one_byte, 1));
}

static void test_crc_only(void)
{
    const uint8_t crc_of_nothing[2] = { 0xFF, 0xFF };
    const uint8_t wrong_crc[2] = { 0x00, 0x00 };

    check_section("2-byte frames: empty payload, CRC only");
    check_true("frame_is_valid(FF FF, len = 2): CRC of 0 bytes is 0xFFFF", frame_is_valid(crc_of_nothing, 2));
    check_false("frame_is_valid(00 00, len = 2)", frame_is_valid(wrong_crc, 2));
}

static void test_good_and_corrupted(void)
{
    uint8_t frame[11];

    check_section("good frame and corrupted copies");
    check_true("good frame \"123456789\" + 29 B1", frame_is_valid(GOOD_FRAME, sizeof(GOOD_FRAME)));

    memcpy(frame, GOOD_FRAME, sizeof(frame));
    frame[4] = (uint8_t)(frame[4] ^ 0x01u);
    check_false("one payload bit flipped", frame_is_valid(frame, sizeof(frame)));

    memcpy(frame, GOOD_FRAME, sizeof(frame));
    frame[9] = 0xB1;
    frame[10] = 0x29;
    check_false("CRC bytes swapped (B1 29: little-endian by mistake)", frame_is_valid(frame, sizeof(frame)));

    memcpy(frame, GOOD_FRAME, sizeof(frame));
    frame[10] = (uint8_t)(frame[10] ^ 0x80u);
    check_false("one CRC bit flipped", frame_is_valid(frame, sizeof(frame)));

    check_false("good bytes but len one too short (last CRC byte missing)",
                frame_is_valid(GOOD_FRAME, sizeof(GOOD_FRAME) - 1u));
}

static void test_build(void)
{
    uint8_t out[16];
    size_t len;
    const uint8_t payload[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };

    check_section("frame_build");

    memset(out, 0xEE, sizeof(out));
    len = frame_build(out, sizeof(out), payload, sizeof(payload));
    check_int("frame_build returns payload_len + 2", 11, (long)len);
    check_bytes("frame_build output = \"123456789\" 29 B1", GOOD_FRAME, out, 11);
    check_u8("frame_build does not write past the frame", 0xEE, out[11]);

    len = frame_build(out, 11, payload, 9);
    check_int("exact fit (out_size 11 for 9 + 2)", 11, (long)len);

    len = frame_build(out, 10, payload, 9);
    check_int("one byte too small -> 0", 0, (long)len);

    len = frame_build(out, 1, payload, 0);
    check_int("out_size 1 cannot even hold the CRC -> 0", 0, (long)len);

    len = frame_build(out, 2, payload, 0);
    check_int("empty payload in 2 bytes -> 2", 2, (long)len);
    check_u8("empty payload: CRC high byte", 0xFF, out[0]);
    check_u8("empty payload: CRC low byte", 0xFF, out[1]);

    /* A huge payload_len must be refused, not wrapped into a small sum. */
    len = frame_build(out, sizeof(out), payload, (size_t)-1);
    check_int("payload_len = SIZE_MAX -> 0 (payload_len + 2 would wrap to 1)", 0, (long)len);
}

static void test_build_then_check(void)
{
    uint8_t out[16];
    const uint8_t payload[3] = { 0x01, 0x03, 0x00 };
    size_t len;

    check_section("frame_build -> frame_is_valid");
    len = frame_build(out, sizeof(out), payload, sizeof(payload));
    check_true("a frame you built is valid", frame_is_valid(out, len));
}

int main(void)
{
    printf("Kata 04 - frame check\n");
    test_too_short();
    test_crc_only();
    test_good_and_corrupted();
    test_build();
    test_build_then_check();
    return check_summary();
}
