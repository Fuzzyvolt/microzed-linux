/*
 * Kata 16 - settings in flash. Your code goes here.
 * Read settings_store.h (the rules, the record layout, the picture),
 * fake_flash.h and README.md first.
 */
#include <string.h>

#include "settings_store.h"

/* ---------------- version migration ---------------- */

bool settings_decode(uint16_t version, const uint8_t *payload, uint16_t len, settings_t *s)
{
    /* TODO:
     *   check version and len: v2 needs SETTINGS_V2_LEN, v1 SETTINGS_V1_LEN,
     *   anything else -> false
     *   settings_defaults(s) first: that gives the fields v1 didn't have
     *   then the v1 fields (offsets in settings_store.h), with get_u32_le / get_u16_le
     *   v2 only: last_reset_cause, and alarm_limit_dc = (int16_t)get_u16_le(...)
     */
    (void)version;
    (void)payload;
    (void)len;
    (void)s;
    return false;
}

/* ---------------- one record ---------------- */

bool ss_record_build(uint8_t slot[SS_SLOT_SIZE], uint16_t version, uint32_t seq,
                     const uint8_t *payload, uint16_t len)
{
    /* TODO:
     *   len too big -> false, before touching slot
     *   whole slot = 0xFF
     *   'S' 'E' 'T' 'T', version, len, seq (put_u16_le / put_u32_le)
     *   payload at offset SS_HEADER_SIZE
     *   CRC-32 of the first SS_HEADER_SIZE + len bytes, right after the payload
     */
    (void)slot;
    (void)version;
    (void)seq;
    (void)payload;
    (void)len;
    return false;
}

bool ss_record_parse(const uint8_t slot[SS_SLOT_SIZE], ss_record_t *rec)
{
    /* TODO:
     *   magic must be 'S' 'E' 'T' 'T'
     *   len = bytes 6..7; len > SS_MAX_PAYLOAD -> false (before using len!)
     *   CRC over bytes 0 .. SS_HEADER_SIZE + len - 1 must equal the 4 bytes after
     *   fill *rec; rec->payload points INTO slot
     */
    (void)slot;
    (void)rec;
    return false;
}

/* ---------------- the store ---------------- */

ss_result_t ss_load(settings_store_t *st, const flash_ops_t *ops)
{
    /* TODO (rules in settings_store.h):
     *   st->ops = ops; defaults, seq 0, sector 0, next_slot 0
     *   slots per sector = ops->sector_size / SS_SLOT_SIZE
     *   for each sector, for each slot:
     *       read it into a local uint8_t slot[SS_SLOT_SIZE] with ops->read
     *           (a read error -> defaults, SS_ERR_FLASH)
     *       blank (all 64 bytes 0xFF)? skip it
     *       not blank: this sector's "one past the last used slot" = i + 1
     *       parse + decode OK and seq higher than the best so far? remember it,
     *           and its sector
     *   set st->sector and st->next_slot as the header says
     */
    (void)ops;
    settings_defaults(&st->current);
    st->seq = 0;
    return SS_ERR_FLASH;
}

ss_result_t ss_save(settings_store_t *st, const settings_t *s)
{
    /* TODO (rules in settings_store.h):
     *   payload: settings_encode(s, payload)
     *   slot: ss_record_build(slot, SETTINGS_VERSION_2, st->seq + 1, payload, SETTINGS_V2_LEN)
     *   sector full? erase the next one (% sector_count), move there, slot 0
     *   program the slot at offset next_slot * SS_SLOT_SIZE
     *   next_slot + 1 and seq + 1 in BOTH cases, success or error
     *   success: st->current = *s
     */
    (void)st;
    (void)s;
    return SS_ERR_FLASH;
}
