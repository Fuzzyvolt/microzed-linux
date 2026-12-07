/*
 * settings_store.h - keep settings in flash, safely. Do not change this
 * file; write exercise.c.
 *
 * ------------------------------------------------------------------------
 * The flash rules (internal flash of an MCU; the STM32H7 here):
 *   - Erase works on a whole SECTOR and sets every byte to 0xFF. It is slow
 *     (about a second for 128 KB) and wears the flash out (10 000 erases).
 *   - Programming can only clear bits (1 -> 0). Only an erase sets them back.
 *   - The STM32H7 programs a 32-byte FLASH WORD at a time (it stores ECC
 *     bits for it). A flash word can be programmed ONCE after an erase,
 *     even if the new data would only clear more bits.
 *   - Power can fail at any moment. A record being written is then "torn":
 *     the first bytes are new, the rest still 0xFF.
 *
 * ------------------------------------------------------------------------
 * The design: an append-only log of records. Each save writes a NEW record
 * in the next free slot; the newest valid record wins. An erase happens only
 * when the sector is full, so the sector wears out 2048 times more slowly.
 *
 *   sector 0                                sector 1
 *   +---------+---------+---------+------+  +---------+-----------+
 *   | seq 7   | seq 8   | seq 9 ~ | FF.. |  | FF ...  (erased)    |
 *   | valid   | valid   | TORN    | free |  |                     |
 *   +---------+---------+---------+------+  +---------+-----------+
 *     slot 0    slot 1    slot 2    slot 3
 *   load: seq 8 wins (seq 9 fails its CRC). Next save: slot 3, seq 9 + 1.
 *
 *   When the sector is full, the next save erases the NEXT sector (sector
 *   1, then back to 0: "ping-pong") and writes there. The old sector still
 *   holds the last good record until the new one is complete, so a power
 *   cut at any moment leaves at least one valid record.
 *
 * ------------------------------------------------------------------------
 * One record fills one SS_SLOT_SIZE slot (two flash words). All numbers
 * are LITTLE-endian:
 *
 *   offset  size  field
 *    0      4     magic     the ASCII bytes 'S' 'E' 'T' 'T'
 *    4      2     version   SETTINGS_VERSION_1 or SETTINGS_VERSION_2
 *    6      2     len       payload bytes, 0 .. SS_MAX_PAYLOAD
 *    8      4     seq       sequence number: 1 for the first record ever,
 *                           then +1 for each save
 *   12      len   payload   the settings (see settings_encode below)
 *   12+len  4     crc       CRC-32 (crc32_ieee) of bytes 0 .. 12+len-1
 *   ...           0xFF      the rest of the slot (programming 0xFF
 *                           changes no bit)
 *
 * A record is valid if: magic matches, len <= SS_MAX_PAYLOAD (check this
 * BEFORE using len), and the CRC matches. Version and payload length are
 * checked by settings_decode().
 */
#ifndef SETTINGS_STORE_H
#define SETTINGS_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SS_FLASH_WORD   32u     /* program unit, written once after an erase */
#define SS_SLOT_SIZE    64u     /* one record, two flash words */
#define SS_HEADER_SIZE  12u
#define SS_CRC_SIZE     4u
#define SS_MAX_PAYLOAD  (SS_SLOT_SIZE - SS_HEADER_SIZE - SS_CRC_SIZE)   /* 48 */

/* ------------------------------------------------------------------------
 * The flash, behind a table of function pointers (kata 15). The store calls
 * only these, so the same store code runs over the test's fake flash on the
 * laptop and over the STM32's real flash (stm32/09-flash-watchdog).
 * 'sector' counts the store's own sectors from 0; 'offset' is in bytes from
 * the start of that sector. All three return 0 on success, negative on error.
 */
typedef struct {
    void *ctx;                  /* passed back to each function */
    uint32_t sector_size;       /* bytes, a multiple of SS_SLOT_SIZE */
    uint32_t sector_count;      /* 2 for ping-pong; 1 works but see README */
    int (*erase_sector)(void *ctx, uint32_t sector);
    /* offset and len: whole flash words (multiples of SS_FLASH_WORD) */
    int (*program)(void *ctx, uint32_t sector, uint32_t offset, const uint8_t *data, uint32_t len);
    int (*read)(void *ctx, uint32_t sector, uint32_t offset, uint8_t *data, uint32_t len);
} flash_ops_t;

/* ------------------------------------------------------------------------
 * The settings. Version 2 added two fields. A device that updates its
 * firmware still has version 1 records in flash, and must not lose them.
 *
 *   v1 payload, 8 bytes:   0 boot_count (4)  4 sample_period_ms (2)
 *                          6 led_brightness  7 flags
 *   v2 payload, 12 bytes:  the 8 bytes of v1, then
 *                          8 last_reset_cause  9 reserved (0)
 *                          10 alarm_limit_dc (2, signed)
 */
#define SETTINGS_VERSION_1  1u
#define SETTINGS_VERSION_2  2u      /* what this firmware writes */
#define SETTINGS_V1_LEN     8u
#define SETTINGS_V2_LEN     12u

typedef struct {
    uint32_t boot_count;
    uint16_t sample_period_ms;  /* default 1000 */
    uint8_t led_brightness;     /* default 50 */
    uint8_t flags;              /* default 0 */
    uint8_t last_reset_cause;   /* v2. default 0 (unknown) */
    int16_t alarm_limit_dc;     /* v2. tenths of a degree C, default 850 (85.0 C) */
} settings_t;

/* ---- Given (settings_given.c) ---- */
void settings_defaults(settings_t *s);
/* Write the v2 payload (SETTINGS_V2_LEN bytes) into 'payload'. */
void settings_encode(const settings_t *s, uint8_t payload[SETTINGS_V2_LEN]);
uint32_t crc32_ieee(const uint8_t *data, size_t len);      /* your kata 03 CRC-32 */
void put_u16_le(uint8_t *p, uint16_t value);                /* kata 02 */
void put_u32_le(uint8_t *p, uint32_t value);
uint16_t get_u16_le(const uint8_t *p);
uint32_t get_u32_le(const uint8_t *p);

/* ------------------------------------------------------------------------
 * You write these (exercise.c).
 */

/*
 * Version migration. Fill *s from a payload of the given version.
 *   v2: exactly SETTINGS_V2_LEN bytes, all fields.
 *   v1: exactly SETTINGS_V1_LEN bytes. The v1 fields come from the payload,
 *       the fields v1 didn't have get their DEFAULT values (not 0).
 * Any other version, or the wrong length for the version: return false.
 */
bool settings_decode(uint16_t version, const uint8_t *payload, uint16_t len, settings_t *s);

/*
 * Build one record in slot[] (layout above), bytes after the CRC = 0xFF.
 * Return false (slot untouched) if len > SS_MAX_PAYLOAD.
 */
bool ss_record_build(uint8_t slot[SS_SLOT_SIZE], uint16_t version, uint32_t seq,
                     const uint8_t *payload, uint16_t len);

typedef struct {
    uint16_t version;
    uint16_t len;
    uint32_t seq;
    const uint8_t *payload;     /* points into the slot */
} ss_record_t;

/* Check one slot. true and *rec filled if it holds a valid record. */
bool ss_record_parse(const uint8_t slot[SS_SLOT_SIZE], ss_record_t *rec);

typedef enum {
    SS_OK = 0,          /* a valid record was found (ss_load), or written (ss_save) */
    SS_DEFAULTS,        /* ss_load: no valid record, current = the defaults */
    SS_ERR_FLASH        /* a flash function returned an error */
} ss_result_t;

typedef struct {
    const flash_ops_t *ops;
    settings_t current;     /* the settings in use */
    uint32_t seq;           /* sequence number of the newest record (0: none yet) */
    uint32_t sector;        /* where the next record goes ... */
    uint32_t next_slot;     /* ... slot index; == slots per sector means full */
} settings_store_t;

/*
 * Scan every slot of every sector.
 *   - The valid record (parse AND decode succeed) with the highest seq wins:
 *     st->current = its settings, st->seq = its seq. Return SS_OK.
 *   - None: st->current = defaults, st->seq = 0. Return SS_DEFAULTS.
 *   - A read fails: defaults, return SS_ERR_FLASH.
 * Then choose where the next record goes:
 *   st->sector    = the sector of the winning record (sector 0 if none)
 *   st->next_slot = one past the LAST USED slot of that sector. A slot is
 *                   used if ANY of its bytes is not 0xFF: torn records and
 *                   junk count. (Not "one past the winner": a torn record
 *                   may come after it, and its flash words are spent.)
 * ss_load never erases or programs.
 */
ss_result_t ss_load(settings_store_t *st, const flash_ops_t *ops);

/*
 * Append *s as a new v2 record with seq = st->seq + 1.
 *   1. If st->sector is full: the next sector is (st->sector + 1) %
 *      sector_count. Erase it, then st->sector = it, st->next_slot = 0.
 *      If the erase fails, return SS_ERR_FLASH and change nothing.
 *   2. Program the record at st->next_slot. Whether that works or not, the
 *      slot and the sequence number are now used up: st->next_slot + 1,
 *      st->seq = the new seq. (A "failed" program may have written a
 *      complete, valid record. The next one must have a higher seq.)
 *   3. On success: st->current = *s, return SS_OK. Else SS_ERR_FLASH.
 */
ss_result_t ss_save(settings_store_t *st, const settings_t *s);

#endif /* SETTINGS_STORE_H */
