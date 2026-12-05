/*
 * Tests for kata 09 - Modbus RTU. Do not edit; fix exercise.c instead.
 *
 * The frames are the examples from the Modbus specification ("MODBUS
 * Application Protocol Specification", function 03) with their RTU CRCs,
 * cross-checked with a separate CRC-16/MODBUS implementation in Python.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "modbus_rtu.h"

static const char *result_name(mb_result_t result)
{
    switch (result) {
    case MB_OK:                 return "MB_OK";
    case MB_ERR_TOO_SHORT:      return "MB_ERR_TOO_SHORT";
    case MB_ERR_CRC:            return "MB_ERR_CRC";
    case MB_ERR_WRONG_SLAVE:    return "MB_ERR_WRONG_SLAVE";
    case MB_ERR_EXCEPTION:      return "MB_ERR_EXCEPTION";
    case MB_ERR_WRONG_FUNCTION: return "MB_ERR_WRONG_FUNCTION";
    case MB_ERR_BYTE_COUNT:     return "MB_ERR_BYTE_COUNT";
    default:                    return "(unknown value)";
    }
}

static void expect(const char *what, mb_result_t expected, mb_result_t actual)
{
    char name[160];

    snprintf(name, sizeof(name), "%s -> %s (got %s)", what, result_name(expected), result_name(actual));
    check_int(name, (long)expected, (long)actual);
}

/* The spec's reply: slave 0x11, 3 registers 0xAE41 0x5652 0x4340, CRC 49 AD. */
static const uint8_t GOOD_REPLY[11] = { 0x11, 0x03, 0x06, 0xAE, 0x41, 0x56, 0x52, 0x43, 0x40, 0x49, 0xAD };
static const uint8_t EXCEPTION_REPLY[5] = { 0x11, 0x83, 0x02, 0xC1, 0x34 };

static void test_crc(void)
{
    const uint8_t check_string[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    const uint8_t spec_request_body[6] = { 0x11, 0x03, 0x00, 0x6B, 0x00, 0x03 };

    check_section("CRC-16/MODBUS");
    check_u16("crc16_modbus(\"123456789\") (check value)", 0x4B37, crc16_modbus(check_string, 9));
    check_u16("crc16_modbus(0 bytes)", 0xFFFF, crc16_modbus(check_string, 0));
    check_u16("crc16_modbus of the spec's request 11 03 00 6B 00 03", 0x8776,
              crc16_modbus(spec_request_body, 6));
}

static void test_build(void)
{
    uint8_t out[10];
    size_t len;
    const uint8_t spec_request[8] = { 0x11, 0x03, 0x00, 0x6B, 0x00, 0x03, 0x76, 0x87 };
    const uint8_t two_regs[8] = { 0x01, 0x03, 0x00, 0x00, 0x00, 0x02, 0xC4, 0x0B };

    check_section("build a request");

    memset(out, 0xEE, sizeof(out));
    len = modbus_build_read_holding(out, sizeof(out), 0x11, 0x006B, 3);
    check_int("length of the request", 8, (long)len);
    check_bytes("spec example: 11 03 00 6B 00 03 76 87 (CRC low byte first)", spec_request, out, 8);
    check_u8("nothing written after the 8 bytes", 0xEE, out[8]);

    len = modbus_build_read_holding(out, sizeof(out), 1, 0, 2);
    check_bytes("slave 1, 2 registers from 0: 01 03 00 00 00 02 C4 0B", two_regs, out, len);

    check_int("out_size 7 -> 0", 0, (long)modbus_build_read_holding(out, 7, 1, 0, 1));
    check_int("slave 0 (broadcast) -> 0", 0, (long)modbus_build_read_holding(out, sizeof(out), 0, 0, 1));
    check_int("slave 248 -> 0", 0, (long)modbus_build_read_holding(out, sizeof(out), 248, 0, 1));
    check_int("slave 247 is allowed", 8, (long)modbus_build_read_holding(out, sizeof(out), 247, 0, 1));
    check_int("count 0 -> 0", 0, (long)modbus_build_read_holding(out, sizeof(out), 1, 0, 0));
    check_int("count 126 -> 0", 0, (long)modbus_build_read_holding(out, sizeof(out), 1, 0, 126));
    check_int("count 125 is allowed", 8, (long)modbus_build_read_holding(out, sizeof(out), 1, 0, 125));
}

static void test_parse_good(void)
{
    uint16_t regs[4] = { 0, 0, 0, 0x1234 };
    uint8_t code = 0;
    mb_result_t result;

    check_section("parse the spec's reply");
    result = modbus_parse_read_holding(GOOD_REPLY, sizeof(GOOD_REPLY), 0x11, 3, regs, &code);
    expect("good reply", MB_OK, result);
    check_u16("regs[0] (big-endian AE 41)", 0xAE41, regs[0]);
    check_u16("regs[1]", 0x5652, regs[1]);
    check_u16("regs[2]", 0x4340, regs[2]);
    check_u16("regs[3] untouched (only 3 asked for)", 0x1234, regs[3]);
}

static void test_parse_errors(void)
{
    uint8_t frame[16];
    uint16_t regs[4];
    uint8_t code = 0;
    mb_result_t result;

    check_section("parse: errors, in the documented order");

    expect("len 0", MB_ERR_TOO_SHORT, modbus_parse_read_holding(GOOD_REPLY, 0, 0x11, 3, regs, &code));
    expect("len 1", MB_ERR_TOO_SHORT, modbus_parse_read_holding(GOOD_REPLY, 1, 0x11, 3, regs, &code));
    expect("len 4", MB_ERR_TOO_SHORT, modbus_parse_read_holding(GOOD_REPLY, 4, 0x11, 3, regs, &code));

    memcpy(frame, GOOD_REPLY, sizeof(GOOD_REPLY));
    frame[4] = (uint8_t)(frame[4] ^ 0x01u);
    expect("one data bit flipped", MB_ERR_CRC, modbus_parse_read_holding(frame, 11, 0x11, 3, regs, &code));

    memcpy(frame, GOOD_REPLY, sizeof(GOOD_REPLY));
    frame[9] = 0xAD;
    frame[10] = 0x49;
    expect("CRC bytes in big-endian order by mistake", MB_ERR_CRC,
           modbus_parse_read_holding(frame, 11, 0x11, 3, regs, &code));

    expect("reply from slave 0x11 while we polled slave 0x12", MB_ERR_WRONG_SLAVE,
           modbus_parse_read_holding(GOOD_REPLY, 11, 0x12, 3, regs, &code));

    code = 0;
    result = modbus_parse_read_holding(EXCEPTION_REPLY, sizeof(EXCEPTION_REPLY), 0x11, 3, regs, &code);
    expect("exception reply 11 83 02 C1 34", MB_ERR_EXCEPTION, result);
    check_u8("exception code 2 (illegal data address)", 0x02, code);

    expect("asked for 2 registers, got 3", MB_ERR_BYTE_COUNT,
           modbus_parse_read_holding(GOOD_REPLY, 11, 0x11, 2, regs, &code));
    expect("asked for 4 registers, got 3", MB_ERR_BYTE_COUNT,
           modbus_parse_read_holding(GOOD_REPLY, 11, 0x11, 4, regs, &code));
}

/* Build a frame with a correct CRC from the first n bytes of 'body'. */
static size_t with_crc(uint8_t *frame, const uint8_t *body, size_t n)
{
    uint16_t crc;

    memcpy(frame, body, n);
    crc = crc16_modbus(frame, n);
    frame[n] = (uint8_t)(crc & 0xFFu);
    frame[n + 1u] = (uint8_t)(crc >> 8);
    return n + 2u;
}

static void test_parse_tricky(void)
{
    uint8_t frame[16];
    uint16_t regs[4] = { 0x1111, 0x2222, 0x3333, 0x4444 };
    uint8_t code = 0;
    size_t len;

    check_section("parse: well-formed CRC but wrong content");

    {
        const uint8_t body[] = { 0x11, 0x04, 0x06, 0xAE, 0x41, 0x56, 0x52, 0x43, 0x40 };
        len = with_crc(frame, body, sizeof(body));
        expect("function 0x04 instead of 0x03", MB_ERR_WRONG_FUNCTION,
               modbus_parse_read_holding(frame, len, 0x11, 3, regs, &code));
    }
    {
        /* byte count says 6, but only 4 data bytes follow (CRC still right) */
        const uint8_t body[] = { 0x11, 0x03, 0x06, 0xAE, 0x41, 0x56, 0x52 };
        len = with_crc(frame, body, sizeof(body));
        expect("byte count 6 but only 4 data bytes in the frame", MB_ERR_BYTE_COUNT,
               modbus_parse_read_holding(frame, len, 0x11, 3, regs, &code));
        check_u16("regs[] not written on an error", 0x1111, regs[0]);
    }
    {
        /* a short exception-shaped frame from a different function code */
        const uint8_t body[] = { 0x11, 0x03, 0x00 };
        len = with_crc(frame, body, sizeof(body));
        expect("5-byte frame, function 3, byte count 0, asked for 1", MB_ERR_BYTE_COUNT,
               modbus_parse_read_holding(frame, len, 0x11, 1, regs, &code));
    }
}

static void test_round_trip(void)
{
    uint8_t request[8];
    size_t len;

    check_section("a request you built has a valid CRC");
    len = modbus_build_read_holding(request, sizeof(request), 5, 0x1000, 10);
    check_u16("crc16_modbus over the whole request (CRC included) is 0", 0x0000,
              crc16_modbus(request, len));
}

int main(void)
{
    printf("Kata 09 - Modbus RTU\n");
    test_crc();
    test_build();
    test_parse_good();
    test_parse_errors();
    test_parse_tricky();
    test_round_trip();
    return check_summary();
}
