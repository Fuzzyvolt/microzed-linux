/*
 * Tests for kata 15 - structs, packing, unions, bit-fields, a command table.
 * Do not edit; fix exercise.c instead.
 *
 * The "expected" values of part 1 come from the compiler itself (sizeof,
 * offsetof, _Alignof), so the test is right on any CPU. Your predictions
 * are meant for gcc on x86-64 or ARM.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "structs.h"

/* ---------------- Part 1 ---------------- */

/* A field_t for a member of type T: its size and alignment. */
#define FIELD(T) { sizeof(T), _Alignof(T) }

#define MAX_FIELDS 8

/* Compare struct_layout() with what the compiler did. */
static void expect_layout(const char *name, const field_t *fields, size_t count,
                          const size_t *real_offsets, size_t real_size)
{
    size_t offsets[MAX_FIELDS];
    size_t size;
    size_t i;
    char what[160];

    for (i = 0; i < MAX_FIELDS; i++) {
        offsets[i] = 0xEEEEu;           /* "not written" */
    }
    size = struct_layout(fields, count, offsets);
    for (i = 0; i < count; i++) {
        snprintf(what, sizeof(what), "%s: offset of field %zu", name, i);
        check_int(what, (long)real_offsets[i], (long)offsets[i]);
    }
    snprintf(what, sizeof(what), "%s: sizeof", name);
    check_int(what, (long)real_size, (long)size);
}

struct t_three_bytes { uint8_t a; uint8_t b; uint8_t c; };
struct t_mixed { uint8_t a; uint16_t b; uint8_t c; uint32_t d; };
struct t_nested { uint8_t tag; struct quiz_b inner; uint8_t end; };
struct t_wide { uint8_t a; uint64_t b; uint16_t c; };

static void test_layout(void)
{
    check_section("part 1: struct_layout() against the compiler");

    {
        const field_t f[] = { FIELD(uint8_t), FIELD(uint32_t), FIELD(uint8_t) };
        const size_t off[] = { offsetof(struct quiz_a, flag), offsetof(struct quiz_a, value),
                               offsetof(struct quiz_a, crc) };
        expect_layout("quiz_a {u8, u32, u8}", f, 3, off, sizeof(struct quiz_a));
    }
    {
        const field_t f[] = { FIELD(uint32_t), FIELD(uint8_t), FIELD(uint8_t) };
        const size_t off[] = { offsetof(struct quiz_b, value), offsetof(struct quiz_b, flag),
                               offsetof(struct quiz_b, crc) };
        expect_layout("quiz_b {u32, u8, u8} (tail padding)", f, 3, off, sizeof(struct quiz_b));
    }
    {
        const field_t f[] = { FIELD(uint16_t), { sizeof(uint8_t[5]), _Alignof(uint8_t) } };
        const size_t off[] = { offsetof(struct quiz_d, id), offsetof(struct quiz_d, data) };
        expect_layout("quiz_d {u16, u8[5]}", f, 2, off, sizeof(struct quiz_d));
    }
    {
        const field_t f[] = { FIELD(uint8_t), FIELD(uint8_t), FIELD(uint8_t) };
        const size_t off[] = { offsetof(struct t_three_bytes, a), offsetof(struct t_three_bytes, b),
                               offsetof(struct t_three_bytes, c) };
        expect_layout("{u8, u8, u8} (no padding at all)", f, 3, off, sizeof(struct t_three_bytes));
    }
    {
        const field_t f[] = { FIELD(uint8_t), FIELD(uint16_t), FIELD(uint8_t), FIELD(uint32_t) };
        const size_t off[] = { offsetof(struct t_mixed, a), offsetof(struct t_mixed, b),
                               offsetof(struct t_mixed, c), offsetof(struct t_mixed, d) };
        expect_layout("{u8, u16, u8, u32}", f, 4, off, sizeof(struct t_mixed));
    }
    {
        const field_t f[] = { FIELD(uint8_t), FIELD(struct quiz_b), FIELD(uint8_t) };
        const size_t off[] = { offsetof(struct t_nested, tag), offsetof(struct t_nested, inner),
                               offsetof(struct t_nested, end) };
        expect_layout("{u8, struct quiz_b, u8} (nested struct)", f, 3, off, sizeof(struct t_nested));
    }
    {
        const field_t f[] = { FIELD(uint8_t), FIELD(uint64_t), FIELD(uint16_t) };
        const size_t off[] = { offsetof(struct t_wide, a), offsetof(struct t_wide, b),
                               offsetof(struct t_wide, c) };
        expect_layout("{u8, u64, u16} (largest alignment is in the middle)", f, 3, off,
                      sizeof(struct t_wide));
    }
}

static void test_predictions(void)
{
    const size_t real_sizeof[QUIZ_SIZEOF_COUNT] = {
        sizeof(struct quiz_a), sizeof(struct quiz_b), sizeof(struct quiz_c),
        sizeof(struct quiz_d), sizeof(struct quiz_e),
    };
    const char *sizeof_names[QUIZ_SIZEOF_COUNT] = {
        "predict sizeof(struct quiz_a)",
        "predict sizeof(struct quiz_b) (same fields, biggest first)",
        "predict sizeof(struct quiz_c) (packed)",
        "predict sizeof(struct quiz_d)",
        "predict sizeof(struct quiz_e) (a struct inside)",
    };
    const size_t real_offsetof[QUIZ_OFFSETOF_COUNT] = {
        offsetof(struct quiz_a, value), offsetof(struct quiz_a, crc), offsetof(struct quiz_c, value),
    };
    const char *offsetof_names[QUIZ_OFFSETOF_COUNT] = {
        "predict offsetof(struct quiz_a, value)",
        "predict offsetof(struct quiz_a, crc)",
        "predict offsetof(struct quiz_c, value) (packed)",
    };
    size_t i;

    check_section("part 1: your predictions (expected = what this compiler did)");
    for (i = 0; i < QUIZ_SIZEOF_COUNT; i++) {
        check_int(sizeof_names[i], (long)real_sizeof[i], (long)predict_sizeof[i]);
    }
    for (i = 0; i < QUIZ_OFFSETOF_COUNT; i++) {
        check_int(offsetof_names[i], (long)real_offsetof[i], (long)predict_offsetof[i]);
    }
}

/* ---------------- Part 2 ---------------- */

/* Encode into buf[1..8]; buf[0] and buf[9] are guard bytes that must stay 0x5A. */
static void expect_wire(const char *what, const reading_t *r, const uint8_t expected[READING_WIRE_LEN])
{
    uint8_t buf[READING_WIRE_LEN + 2u];
    char name[160];

    memset(buf, 0x5A, sizeof(buf));
    reading_to_wire(r, &buf[1]);
    check_bytes(what, expected, &buf[1], READING_WIRE_LEN);
    snprintf(name, sizeof(name), "%s: guard bytes before and after untouched", what);
    check_true(name, buf[0] == 0x5Au && buf[READING_WIRE_LEN + 1u] == 0x5Au);
}

static void test_wire(void)
{
    reading_t r;
    const uint8_t wire1[READING_WIRE_LEN] = { 0x07, 0x12, 0x34, 0x56, 0x78, 0xFF, 0xFE, 0x81 };
    const uint8_t wire2[READING_WIRE_LEN] = { 0xC8, 0x89, 0xAB, 0xCD, 0xEF, 0x04, 0xD2, 0x00 };
    const uint8_t wire3[READING_WIRE_LEN] = { 0x01, 0x00, 0x00, 0x00, 0x2A, 0x80, 0x00, 0x7F };

    check_section("part 2: reading_to_wire, 8 bytes big-endian, no padding");
    printf("  info  sizeof(reading_t) = %zu here, the wire format is %u bytes\n",
           sizeof(reading_t), READING_WIRE_LEN);

    /* Fill the padding with 0xAA, as leftover stack data would. memcpy of
     * the struct would put those bytes on the wire. */
    memset(&r, 0xAA, sizeof(r));
    r.sensor_id = 0x07;
    r.timestamp_ms = 0x12345678u;
    r.temp_cdeg = -2;
    r.status = 0x81;
    expect_wire("id 7, t 0x12345678, temp -2 (FF FE), status 0x81", &r, wire1);

    memset(&r, 0xAA, sizeof(r));
    r.sensor_id = 0xC8;
    r.timestamp_ms = 0x89ABCDEFu;
    r.temp_cdeg = 1234;
    r.status = 0x00;
    expect_wire("id 200, t 0x89ABCDEF, temp 12.34 C (04 D2)", &r, wire2);

    memset(&r, 0xAA, sizeof(r));
    r.sensor_id = 0x01;
    r.timestamp_ms = 42u;
    r.temp_cdeg = INT16_MIN;
    r.status = 0x7F;
    expect_wire("temp -32768 (80 00)", &r, wire3);
}

/* ---------------- Part 3 ---------------- */

static void test_float_bits(void)
{
    check_section("part 3a: float_bits, type punning with a union");
    check_u32("1.0f", 0x3F800000u, float_bits(1.0f));
    check_u32("-2.5f", 0xC0200000u, float_bits(-2.5f));
    check_u32("0.1f (not exact in binary)", 0x3DCCCCCDu, float_bits(0.1f));
    check_u32("0.0f", 0x00000000u, float_bits(0.0f));
    check_u32("-0.0f (only the sign bit)", 0x80000000u, float_bits(-0.0f));
}

/*
 * Run msg_parse on a heap copy of exactly 'len' bytes, placed at the very end
 * of its block, so AddressSanitizer reports any read past the end of the
 * frame (even for len 0).
 */
static bool parse_exact(const uint8_t *bytes, size_t len, msg_t *out)
{
    uint8_t *block = malloc(len + 1u);
    uint8_t *frame = block + 1;
    bool ok;

    if (len > 0u) {
        memcpy(frame, bytes, len);
    }
    ok = msg_parse(frame, len, out);
    free(block);
    return ok;
}

/* A msg_t with a wrong tag and garbage contents, to see what msg_parse fills in. */
static void msg_prefill(msg_t *m)
{
    memset(m, 0, sizeof(*m));
    m->type = 0xEE;
    m->u.set_led.led = 0xEE;
    m->u.set_led.on = true;
}

static void test_msg_parse(void)
{
    msg_t m;
    const uint8_t ping[] = { 0x00 };
    const uint8_t ping_long[] = { 0x00, 0x00 };
    const uint8_t led_on[] = { 0x01, 0x03, 0x01 };
    const uint8_t led_off[] = { 0x01, 0x00, 0x00 };
    const uint8_t led_bad_on[] = { 0x01, 0x03, 0x02 };
    const uint8_t led_short[] = { 0x01, 0x03 };
    const uint8_t period_500[] = { 0x02, 0x01, 0xF4 };
    const uint8_t period_60000[] = { 0x02, 0xEA, 0x60 };
    const uint8_t period_long[] = { 0x02, 0x01, 0xF4, 0x00 };
    const uint8_t unknown_3[] = { 0x03, 0x00, 0x00 };
    const uint8_t unknown_ff[] = { 0xFF };

    check_section("part 3b: msg_parse, a tagged union");

    msg_prefill(&m);
    check_true("ping (00) accepted", parse_exact(ping, sizeof(ping), &m));
    check_int("ping: tag set to MSG_PING", MSG_PING, m.type);

    msg_prefill(&m);
    check_true("set_led 01 03 01 accepted", parse_exact(led_on, sizeof(led_on), &m));
    check_int("set_led: tag set to MSG_SET_LED", MSG_SET_LED, m.type);
    check_int("set_led: led", 3, m.u.set_led.led);
    check_true("set_led: on", m.u.set_led.on);

    msg_prefill(&m);
    check_true("set_led 01 00 00 accepted", parse_exact(led_off, sizeof(led_off), &m));
    check_int("set_led 01 00 00: led", 0, m.u.set_led.led);
    check_false("set_led 01 00 00: off", m.u.set_led.on);

    msg_prefill(&m);
    check_true("set_period 02 01 F4 accepted", parse_exact(period_500, sizeof(period_500), &m));
    check_int("set_period: tag set to MSG_SET_PERIOD", MSG_SET_PERIOD, m.type);
    check_int("set_period 02 01 F4: 500 ms", 500, m.u.set_period.period_ms);
    check_true("set_period 02 EA 60 accepted", parse_exact(period_60000, sizeof(period_60000), &m));
    check_int("set_period 02 EA 60: 60000 ms", 60000, m.u.set_period.period_ms);

    check_false("empty frame (len 0)", parse_exact(ping, 0, &m));
    check_false("ping with an extra byte", parse_exact(ping_long, sizeof(ping_long), &m));
    check_false("set_led with 'on' = 2", parse_exact(led_bad_on, sizeof(led_bad_on), &m));
    check_false("set_led one byte short", parse_exact(led_short, sizeof(led_short), &m));
    check_false("set_period one byte too long", parse_exact(period_long, sizeof(period_long), &m));
    check_false("unknown type 03", parse_exact(unknown_3, sizeof(unknown_3), &m));
    check_false("unknown type FF", parse_exact(unknown_ff, sizeof(unknown_ff), &m));
}

/* ---------------- Part 4 ---------------- */

typedef struct {
    int calls;
    uint8_t last_type;
} dispatch_log_t;

static int handle_ping(const msg_t *msg, void *ctx)
{
    dispatch_log_t *log = ctx;

    log->calls++;
    log->last_type = msg->type;
    return 10;
}

static int handle_period(const msg_t *msg, void *ctx)
{
    dispatch_log_t *log = ctx;

    log->calls++;
    log->last_type = msg->type;
    return 30;
}

static void expect_dispatch(const char *what, const cmd_handler_t *table, size_t table_len,
                            uint8_t type, int expected_ret, int expected_calls)
{
    dispatch_log_t log = { 0, 0xEE };
    msg_t m;
    char name[160];

    memset(&m, 0, sizeof(m));
    m.type = type;
    snprintf(name, sizeof(name), "%s: return value", what);
    check_int(name, expected_ret, cmd_dispatch(table, table_len, &m, &log));
    snprintf(name, sizeof(name), "%s: handler calls", what);
    check_int(name, expected_calls, log.calls);
    if (expected_calls == 1 && log.calls == 1) {
        snprintf(name, sizeof(name), "%s: the handler saw this message and ctx", what);
        check_int(name, type, log.last_type);
    }
}

static void test_dispatch(void)
{
    /* On the heap with exactly 3 entries, so a read of table[3] is reported. */
    cmd_handler_t *table = malloc(3u * sizeof(*table));

    table[MSG_PING] = handle_ping;
    table[MSG_SET_LED] = NULL;              /* not implemented in this build */
    table[MSG_SET_PERIOD] = handle_period;

    check_section("part 4: cmd_dispatch, a table of function pointers");
    expect_dispatch("type 0 -> handle_ping", table, 3, MSG_PING, 10, 1);
    expect_dispatch("type 2 -> handle_period", table, 3, MSG_SET_PERIOD, 30, 1);
    expect_dispatch("type 1, a NULL entry", table, 3, MSG_SET_LED, CMD_ERR_UNKNOWN, 0);
    expect_dispatch("type 3 == table_len (one past the end)", table, 3, 3, CMD_ERR_UNKNOWN, 0);
    expect_dispatch("type 255", table, 3, 255, CMD_ERR_UNKNOWN, 0);
    expect_dispatch("type 0 with an empty table", table, 0, MSG_PING, CMD_ERR_UNKNOWN, 0);
    free(table);
}

/* ---------------- Part 5 ---------------- */

static void test_bitfield(void)
{
    quiz_bitfield_t q;

    check_section("part 5: bit-fields (expected = what this compiler did)");
    q.word = 0;
    q.bits.ready = 1;
    q.bits.mode = 2;
    q.bits.error = 1;
    check_u32("predict the word after ready = 1, mode = 2, error = 1", q.word, predict_bitfield_word);
    printf("  info  sizeof(quiz_bitfield_t) = %zu, 'ready' is bit %s here\n", sizeof(q),
           (q.word & 1u) != 0u ? "0 (first field at the low end)" : "31 (first field at the high end)");
}

int main(void)
{
    printf("Kata 15 - structs, packing, unions, bit-fields, a command table\n");
    test_layout();
    test_predictions();
    test_wire();
    test_float_bits();
    test_msg_parse();
    test_dispatch();
    test_bitfield();
    return check_summary();
}
