/*
 * Tests for kata 03 - CRC. Do not edit; fix exercise.c instead.
 *
 * Expected values come from the standard check value ("123456789") and were
 * cross-checked with Python: binascii.crc_hqx(data, 0xFFFF) for CRC-16/CCITT-FALSE
 * and zlib.crc32(data) for CRC-32.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "crc.h"

static const uint8_t CHECK_STRING[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };

static void test_crc16(void)
{
    const uint8_t letter_a[1] = { 'A' };
    const uint8_t zeros[4] = { 0, 0, 0, 0 };

    check_section("CRC-16/CCITT-FALSE");
    check_u16("crc16 of \"123456789\" (the check value)", 0x29B1, crc16_ccitt_false(CHECK_STRING, 9));
    check_u16("crc16 of 0 bytes = the initial value", 0xFFFF, crc16_ccitt_false(CHECK_STRING, 0));
    check_u16("crc16 of \"A\"", 0xB915, crc16_ccitt_false(letter_a, 1));
    check_u16("crc16 of 00 00 00 00", 0x84C0, crc16_ccitt_false(zeros, 4));
}

static void test_crc16_in_pieces(void)
{
    uint16_t crc;

    check_section("CRC-16 fed in pieces (as bytes arrive from a UART)");

    crc = CRC16_CCITT_INIT;
    crc = crc16_ccitt_update(crc, &CHECK_STRING[0], 4);   /* "1234"  */
    crc = crc16_ccitt_update(crc, &CHECK_STRING[4], 5);   /* "56789" */
    check_u16("crc16 of \"1234\" then \"56789\"", 0x29B1, crc);

    crc = CRC16_CCITT_INIT;
    {
        size_t i;
        for (i = 0; i < 9; i++) {
            crc = crc16_ccitt_update(crc, &CHECK_STRING[i], 1);
        }
    }
    check_u16("crc16 fed one byte at a time", 0x29B1, crc);
}

static void test_crc32(void)
{
    const uint8_t letter_a[1] = { 'A' };
    const uint8_t zeros[4] = { 0, 0, 0, 0 };

    check_section("CRC-32 (IEEE)");
    check_u32("crc32 of \"123456789\" (the check value)", 0xCBF43926u, crc32_ieee(CHECK_STRING, 9));
    check_u32("crc32 of 0 bytes", 0x00000000u, crc32_ieee(CHECK_STRING, 0));
    check_u32("crc32 of \"A\"", 0xD3D99E8Bu, crc32_ieee(letter_a, 1));
    check_u32("crc32 of 00 00 00 00", 0x2144DF1Cu, crc32_ieee(zeros, 4));
}

/* A CRC must notice a single flipped bit anywhere in the message. */
static void test_detects_bit_flip(void)
{
    uint8_t copy[9];
    int byte_index;
    int bit;
    int missed16 = 0;
    int missed32 = 0;

    check_section("a single flipped bit always changes the CRC");
    for (byte_index = 0; byte_index < 9; byte_index++) {
        for (bit = 0; bit < 8; bit++) {
            memcpy(copy, CHECK_STRING, sizeof(copy));
            copy[byte_index] = (uint8_t)(copy[byte_index] ^ (1u << bit));
            if (crc16_ccitt_false(copy, 9) == 0x29B1) {
                missed16 = missed16 + 1;
            }
            if (crc32_ieee(copy, 9) == 0xCBF43926u) {
                missed32 = missed32 + 1;
            }
        }
    }
    check_int("crc16: flips (out of 72) that gave the same CRC", 0, missed16);
    check_int("crc32: flips (out of 72) that gave the same CRC", 0, missed32);
}

int main(void)
{
    printf("Kata 03 - CRC\n");
    test_crc16();
    test_crc16_in_pieces();
    test_crc32();
    test_detects_bit_flip();
    return check_summary();
}
