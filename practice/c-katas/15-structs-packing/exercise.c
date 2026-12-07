/*
 * Kata 15 - structs, packing, unions, bit-fields, a command table.
 * Your code goes here. Read structs.h (the pictures) and README.md first.
 */
#include "structs.h"

/* ---------------- Part 1: padding ---------------- */

size_t struct_layout(const field_t *fields, size_t count, size_t *offsets)
{
    /* TODO:
     *   end = 0, max_align = 1
     *   for each field i:
     *       offsets[i] = end rounded up to fields[i].align
     *       end = offsets[i] + fields[i].size
     *       remember the largest align
     *   return end rounded up to the largest align
     *
     * Round x up to a (a power of two): (x + a - 1) & ~(a - 1).
     * Or without the bit trick: ((x + a - 1) / a) * a.
     */
    (void)fields;
    (void)count;
    (void)offsets;
    return 0;
}

/*
 * TODO: predict first, from the pictures in structs.h. Write your numbers
 * here before running make. Then let the tests tell you which were wrong.
 */
const size_t predict_sizeof[QUIZ_SIZEOF_COUNT] = {
    0,      /* sizeof(struct quiz_a) */
    0,      /* sizeof(struct quiz_b) */
    0,      /* sizeof(struct quiz_c), packed */
    0,      /* sizeof(struct quiz_d) */
    0,      /* sizeof(struct quiz_e) */
};

const size_t predict_offsetof[QUIZ_OFFSETOF_COUNT] = {
    0,      /* offsetof(struct quiz_a, value) */
    0,      /* offsetof(struct quiz_a, crc) */
    0,      /* offsetof(struct quiz_c, value), packed */
};

/* ---------------- Part 2: a struct on the wire ---------------- */

void reading_to_wire(const reading_t *r, uint8_t out[READING_WIRE_LEN])
{
    /* TODO: one byte at a time, with shifts, big-endian (structs.h).
     *   out[0] = sensor_id
     *   out[1..4] = timestamp_ms, high byte first
     *   out[5..6] = temp_cdeg: convert to uint16_t first, then shift
     *   out[7] = status
     * Not memcpy(out, r, ...): the padding and the CPU's byte order would go too.
     */
    (void)r;
    (void)out;
}

/* ---------------- Part 3: unions ---------------- */

uint32_t float_bits(float f)
{
    /* TODO: a local union { float f; uint32_t u; }: write .f, return .u */
    (void)f;
    return 0;
}

bool msg_parse(const uint8_t *frame, size_t len, msg_t *out)
{
    /* TODO:
     *   len 0 -> false (there is no type byte to read)
     *   out->type = frame[0]
     *   switch on the type:
     *     MSG_PING:       len must be 1
     *     MSG_SET_LED:    len must be 3; frame[2] must be 0 or 1;
     *                     fill out->u.set_led
     *     MSG_SET_PERIOD: len must be 3; fill out->u.set_period (big-endian)
     *     anything else:  false
     */
    (void)frame;
    (void)len;
    (void)out;
    return false;
}

/* ---------------- Part 4: a command table ---------------- */

int cmd_dispatch(const cmd_handler_t *table, size_t table_len, const msg_t *msg, void *ctx)
{
    /* TODO:
     *   if msg->type is not a valid index of table: CMD_ERR_UNKNOWN
     *   if table[msg->type] is NULL:                CMD_ERR_UNKNOWN
     *   otherwise: return table[msg->type](msg, ctx)
     * Valid indexes are 0 .. table_len - 1.
     */
    (void)table;
    (void)table_len;
    (void)msg;
    (void)ctx;
    return 0;
}

/* ---------------- Part 5: bit-fields ---------------- */

/* TODO: the 32-bit word after ready = 1, mode = 2, error = 1 (structs.h).
 * Draw the 32 bits first. Which end does the first bit-field go to? */
const uint32_t predict_bitfield_word = 0xFFFFFFFFu;
