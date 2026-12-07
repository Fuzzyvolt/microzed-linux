/*
 * structs.h - kata 15: struct layout, packing, unions, bit-fields and a
 * command table. Do not change this file; write exercise.c.
 *
 * ------------------------------------------------------------------------
 * Part 1: padding. Each field starts at a multiple of its alignment, and
 * the whole struct is a multiple of its largest alignment (so that the
 * second element of an array is aligned too).
 *
 *   struct quiz_a { uint8_t flag; uint32_t value; uint8_t crc; };
 *
 *   offset  0    1    2    3    4    5    6    7    8    9   10   11
 *         [flag][pad][pad][pad][ value             ][crc ][pad][pad][pad]
 *                                                    sizeof = 12, not 6
 *
 *   Biggest fields first and the same 3 fields take 8 bytes (quiz_b).
 *
 * struct_layout() does what the compiler does: given each field's size
 * and alignment, in order, it fills offsets[] and returns the sizeof.
 *   offset of a field = end of the previous field, rounded UP to the
 *                       field's alignment
 *   sizeof            = end of the last field, rounded UP to the LARGEST
 *                       alignment of all the fields
 * Alignments are powers of two. count >= 1.
 */
#ifndef STRUCTS_H
#define STRUCTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t size;        /* sizeof the field */
    size_t align;       /* _Alignof the field: 1, 2, 4 or 8 */
} field_t;

size_t struct_layout(const field_t *fields, size_t count, size_t *offsets);

/* The quiz: predict sizeof and offsetof before you run the tests
 * (predict_sizeof[] and predict_offsetof[] in exercise.c). The answers are
 * for gcc on x86-64 (your laptop) and on ARM (the MicroZed and the STM32):
 * there, uint16_t aligns to 2 and uint32_t to 4. */
struct quiz_a { uint8_t flag; uint32_t value; uint8_t crc; };
struct quiz_b { uint32_t value; uint8_t flag; uint8_t crc; };
struct quiz_c { uint8_t flag; uint32_t value; uint8_t crc; } __attribute__((packed));
struct quiz_d { uint16_t id; uint8_t data[5]; };
struct quiz_e { uint8_t tag; struct quiz_b inner; };

#define QUIZ_SIZEOF_COUNT   5   /* sizeof quiz_a, quiz_b, quiz_c, quiz_d, quiz_e */
#define QUIZ_OFFSETOF_COUNT 3   /* offsetof (quiz_a, value), (quiz_a, crc), (quiz_c, value) */

extern const size_t predict_sizeof[QUIZ_SIZEOF_COUNT];
extern const size_t predict_offsetof[QUIZ_OFFSETOF_COUNT];

/* ------------------------------------------------------------------------
 * Part 2: a struct on the wire. Never memcpy() a struct into a message:
 * the padding goes along (whatever bytes were in it), and the byte order
 * is the CPU's. Write each field with shifts (kata 02).
 *
 *   reading_t in memory (gcc, x86-64 and ARM), 12 bytes:
 *     [id][pad][pad][pad][ timestamp_ms ][ temp ][status][pad]
 *
 *   on the wire, READING_WIRE_LEN = 8 bytes, BIG-endian, no padding:
 *     0       1..4               5..6             7
 *     [id]   [timestamp_ms BE]  [temp_cdeg BE]   [status]
 *
 * temp_cdeg is signed (-1234 = -12.34 C). On the wire it is the 16-bit
 * two's complement pattern: -2 is FF FE.
 */
typedef struct {
    uint8_t sensor_id;
    uint32_t timestamp_ms;
    int16_t temp_cdeg;
    uint8_t status;
} reading_t;

#define READING_WIRE_LEN 8u

void reading_to_wire(const reading_t *r, uint8_t out[READING_WIRE_LEN]);

/* ------------------------------------------------------------------------
 * Part 3: unions.
 *
 * a) Type punning: all members of a union share the same bytes. Write a
 *    float member, read a uint32_t member, and you get the float's IEEE 754
 *    bit pattern. C allows this (C11 6.5.2.3, footnote 95); C++ does not
 *    (there, use memcpy). Converting with (uint32_t)f is different: that
 *    gives the number 1 for 1.0f, not its bits.
 *
 *      1.0f  -> 0x3F800000      -2.5f -> 0xC0200000
 */
uint32_t float_bits(float f);

/*
 * b) A tagged union: one message type with different contents. 'type' is
 *    the tag that says which member of 'u' is valid. Reading another member
 *    gives garbage, so always switch on the tag first.
 *
 *    frame bytes                 len   meaning
 *    00                          1     MSG_PING
 *    01  led  on                 3     MSG_SET_LED: led number, on = 0 or 1
 *    02  hi   lo                 3     MSG_SET_PERIOD: period_ms, BIG-endian
 *
 *    msg_parse() returns false, and *out is not to be trusted, for: len 0,
 *    an unknown type, a length that isn't exactly the one above, or an 'on'
 *    byte other than 0 or 1.
 */
#define MSG_PING        0u
#define MSG_SET_LED     1u
#define MSG_SET_PERIOD  2u
#define MSG_TYPE_COUNT  3u

typedef struct {
    uint8_t type;                   /* the tag: MSG_... */
    union {
        struct {
            uint8_t led;
            bool on;
        } set_led;                  /* valid when type == MSG_SET_LED */
        struct {
            uint16_t period_ms;
        } set_period;               /* valid when type == MSG_SET_PERIOD */
    } u;                            /* MSG_PING has no content */
} msg_t;

bool msg_parse(const uint8_t *frame, size_t len, msg_t *out);

/* ------------------------------------------------------------------------
 * Part 4: a command table. An array of function pointers, indexed by the
 * message type, replaces a long switch:
 *
 *   table[0] = handle_ping
 *   table[1] = NULL            not implemented in this build
 *   table[2] = handle_period
 *
 * cmd_dispatch() calls table[msg->type](msg, ctx) and returns what the
 * handler returns. If msg->type is not a valid index (type >= table_len),
 * or the entry is NULL, it calls nothing and returns CMD_ERR_UNKNOWN.
 * The type comes from outside (a UART, the network): an unchecked index
 * here jumps to whatever address lies past the end of the table.
 */
#define CMD_ERR_UNKNOWN (-1)

typedef int (*cmd_handler_t)(const msg_t *msg, void *ctx);

int cmd_dispatch(const cmd_handler_t *table, size_t table_len, const msg_t *msg, void *ctx);

/* ------------------------------------------------------------------------
 * Part 5: bit-fields. Predict the 32-bit word after
 *     q.word = 0;  q.bits.ready = 1;  q.bits.mode = 2;  q.bits.error = 1;
 * (predict_bitfield_word in exercise.c). The C standard leaves the order of
 * bit-fields to the compiler: this answer is right for gcc on x86 and on
 * little-endian ARM, and wrong on some other compilers and CPUs. That is
 * why register and wire layouts use masks and shifts (kata 05), not
 * bit-fields.
 */
typedef union {
    struct {
        unsigned int ready : 1;
        unsigned int mode : 2;
        unsigned int error : 1;
    } bits;
    uint32_t word;
} quiz_bitfield_t;

extern const uint32_t predict_bitfield_word;

#endif /* STRUCTS_H */
