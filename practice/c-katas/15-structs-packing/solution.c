/*
 * Kata 15 - model solution. Compare with your exercise.c when you are done.
 */
#include "structs.h"

/* ---------------- Part 1: padding ---------------- */

/* Round x up to a multiple of a. a is a power of two. */
static size_t round_up(size_t x, size_t a)
{
    return (x + a - 1u) & ~(a - 1u);
}

size_t struct_layout(const field_t *fields, size_t count, size_t *offsets)
{
    size_t end = 0;
    size_t max_align = 1;
    size_t i;

    for (i = 0; i < count; i++) {
        offsets[i] = round_up(end, fields[i].align);
        end = offsets[i] + fields[i].size;
        if (fields[i].align > max_align) {
            max_align = fields[i].align;
        }
    }
    /* Tail padding: in an array, the next element must be aligned too. */
    return round_up(end, max_align);
}

const size_t predict_sizeof[QUIZ_SIZEOF_COUNT] = {
    12,     /* quiz_a: 1 + 3 pad + 4 + 1 + 3 pad */
    8,      /* quiz_b: 4 + 1 + 1 + 2 pad */
    6,      /* quiz_c: packed, no padding at all */
    8,      /* quiz_d: 2 + 5 + 1 pad (aligned to 2) */
    12,     /* quiz_e: 1 + 3 pad + 8 (inner aligns to 4, like its uint32_t) */
};

const size_t predict_offsetof[QUIZ_OFFSETOF_COUNT] = {
    4,      /* quiz_a.value */
    8,      /* quiz_a.crc */
    1,      /* quiz_c.value: packed, so it is misaligned */
};

/* ---------------- Part 2: a struct on the wire ---------------- */

void reading_to_wire(const reading_t *r, uint8_t out[READING_WIRE_LEN])
{
    uint16_t temp = (uint16_t)r->temp_cdeg;     /* the two's complement bits */

    out[0] = r->sensor_id;
    out[1] = (uint8_t)(r->timestamp_ms >> 24);
    out[2] = (uint8_t)(r->timestamp_ms >> 16);
    out[3] = (uint8_t)(r->timestamp_ms >> 8);
    out[4] = (uint8_t)(r->timestamp_ms & 0xFFu);
    out[5] = (uint8_t)(temp >> 8);
    out[6] = (uint8_t)(temp & 0xFFu);
    out[7] = r->status;
}

/* ---------------- Part 3: unions ---------------- */

uint32_t float_bits(float f)
{
    union {
        float f;
        uint32_t u;
    } pun;

    pun.f = f;
    return pun.u;
}

bool msg_parse(const uint8_t *frame, size_t len, msg_t *out)
{
    if (len == 0u) {
        return false;
    }
    out->type = frame[0];

    switch (out->type) {
    case MSG_PING:
        return len == 1u;

    case MSG_SET_LED:
        if (len != 3u || frame[2] > 1u) {
            return false;
        }
        out->u.set_led.led = frame[1];
        out->u.set_led.on = (frame[2] == 1u);
        return true;

    case MSG_SET_PERIOD:
        if (len != 3u) {
            return false;
        }
        out->u.set_period.period_ms = (uint16_t)(((uint16_t)frame[1] << 8) | frame[2]);
        return true;

    default:
        return false;
    }
}

/* ---------------- Part 4: a command table ---------------- */

int cmd_dispatch(const cmd_handler_t *table, size_t table_len, const msg_t *msg, void *ctx)
{
    cmd_handler_t handler;

    if (msg->type >= table_len) {       /* >=, not >: table[table_len] is past the end */
        return CMD_ERR_UNKNOWN;
    }
    handler = table[msg->type];
    if (handler == NULL) {
        return CMD_ERR_UNKNOWN;
    }
    return handler(msg, ctx);
}

/* ---------------- Part 5: bit-fields ---------------- */

/* gcc on x86 and little-endian ARM: first field at bit 0.
 *   ready = 1 at bit 0, mode = 2 (binary 10) at bits 2..1, error = 1 at bit 3
 *   1 + (2 << 1) + (1 << 3) = 1 + 4 + 8 = 13 = 0xD */
const uint32_t predict_bitfield_word = 0x0000000Du;
