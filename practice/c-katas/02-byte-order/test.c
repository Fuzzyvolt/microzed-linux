/*
 * Tests for kata 02 - byte order. Do not edit; fix exercise.c instead.
 *
 * Every buffer has guard bytes (0xEE) on both sides and the value is written
 * at an odd offset, so the tests also catch writing one byte too many or
 * assuming the buffer is aligned.
 */
#include <stdio.h>
#include <string.h>

#include "byte_order.h"
#include "check.h"

#define GUARD 0xEEu

/* A 10-byte buffer full of guard bytes. The value goes at offset 1. */
static void fill_guards(uint8_t *buf, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        buf[i] = GUARD;
    }
}

static void test_put_u16_be(void)
{
    uint8_t buf[6];
    const uint8_t expected[6] = { GUARD, 0xAB, 0xCD, GUARD, GUARD, GUARD };

    check_section("put_u16_be(0xABCD)");
    fill_guards(buf, sizeof(buf));
    put_u16_be(&buf[1], 0xABCD);
    check_bytes("put_u16_be(0xABCD) writes AB CD and nothing else", expected, buf, sizeof(buf));
}

static void test_get_u16_be(void)
{
    const uint8_t buf[3] = { GUARD, 0xFE, 0x01 };

    check_section("get_u16_be");
    check_u16("get_u16_be(FE 01)", 0xFE01, get_u16_be(&buf[1]));
}

static void test_put_u32_be(void)
{
    uint8_t buf[8];
    const uint8_t expected_1234[8] = { GUARD, 0x12, 0x34, 0x56, 0x78, GUARD, GUARD, GUARD };
    const uint8_t expected_ff01[8] = { GUARD, 0xFF, 0x00, 0x00, 0x01, GUARD, GUARD, GUARD };

    check_section("put_u32_be");

    fill_guards(buf, sizeof(buf));
    put_u32_be(&buf[1], 0x12345678u);
    check_bytes("put_u32_be(0x12345678) writes 12 34 56 78", expected_1234, buf, sizeof(buf));

    fill_guards(buf, sizeof(buf));
    put_u32_be(&buf[1], 0xFF000001u);
    check_bytes("put_u32_be(0xFF000001) writes FF 00 00 01", expected_ff01, buf, sizeof(buf));
}

static void test_get_u32_be(void)
{
    const uint8_t buf_1234[5] = { GUARD, 0x12, 0x34, 0x56, 0x78 };
    const uint8_t buf_ff01[5] = { GUARD, 0xFF, 0x00, 0x00, 0x01 };
    const uint8_t buf_80[5]   = { GUARD, 0x80, 0x00, 0x00, 0x00 };

    check_section("get_u32_be (the 0xFF and 0x80 cases need the cast before the shift)");
    check_u32("get_u32_be(12 34 56 78)", 0x12345678u, get_u32_be(&buf_1234[1]));
    check_u32("get_u32_be(FF 00 00 01)", 0xFF000001u, get_u32_be(&buf_ff01[1]));
    check_u32("get_u32_be(80 00 00 00)", 0x80000000u, get_u32_be(&buf_80[1]));
}

static void test_le(void)
{
    uint8_t buf[8];
    const uint8_t expected[8] = { GUARD, 0x78, 0x56, 0x34, 0x12, GUARD, GUARD, GUARD };
    const uint8_t buf_ff01[5] = { GUARD, 0x01, 0x00, 0x00, 0xFF };

    check_section("little-endian");
    fill_guards(buf, sizeof(buf));
    put_u32_le(&buf[1], 0x12345678u);
    check_bytes("put_u32_le(0x12345678) writes 78 56 34 12", expected, buf, sizeof(buf));
    check_u32("get_u32_le(78 56 34 12)", 0x12345678u, get_u32_le(&buf[1]));
    check_u32("get_u32_le(01 00 00 FF)", 0xFF000001u, get_u32_le(&buf_ff01[1]));
}

/* put then get must give the value back, for a spread of values. */
static void test_round_trip(void)
{
    const uint32_t values[] = { 0u, 1u, 0x7Fu, 0x80u, 0xFFu, 0x100u, 0x8000u,
                                0x7FFFFFFFu, 0x80000000u, 0xDEADBEEFu, 0xFFFFFFFFu };
    size_t count = sizeof(values) / sizeof(values[0]);
    size_t i;
    uint8_t buf[4];
    char name[80];

    check_section("round trip put -> get");
    for (i = 0; i < count; i++) {
        uint32_t value = values[i];

        put_u32_be(buf, value);
        snprintf(name, sizeof(name), "BE round trip of 0x%08X", (unsigned int)value);
        check_u32(name, value, get_u32_be(buf));

        put_u32_le(buf, value);
        snprintf(name, sizeof(name), "LE round trip of 0x%08X", (unsigned int)value);
        check_u32(name, value, get_u32_le(buf));
    }
}

int main(void)
{
    printf("Kata 02 - byte order\n");
    test_put_u16_be();
    test_get_u16_be();
    test_put_u32_be();
    test_get_u32_be();
    test_le();
    test_round_trip();
    return check_summary();
}
