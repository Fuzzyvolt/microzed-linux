/*
 * Kata 16 - model solution. Compare with your exercise.c when you are done.
 * The STM32 project 09 links this file to run the same store on real flash.
 */
#include <string.h>

#include "settings_store.h"

static const uint8_t k_magic[4] = { 'S', 'E', 'T', 'T' };

/* ---------------- version migration ---------------- */

bool settings_decode(uint16_t version, const uint8_t *payload, uint16_t len, settings_t *s)
{
    if (version == SETTINGS_VERSION_2) {
        if (len != SETTINGS_V2_LEN) {
            return false;
        }
    } else if (version == SETTINGS_VERSION_1) {
        if (len != SETTINGS_V1_LEN) {
            return false;
        }
    } else {
        return false;               /* unknown: maybe written by newer firmware */
    }

    settings_defaults(s);           /* fields an old version didn't have */
    s->boot_count = get_u32_le(&payload[0]);
    s->sample_period_ms = get_u16_le(&payload[4]);
    s->led_brightness = payload[6];
    s->flags = payload[7];
    if (version == SETTINGS_VERSION_2) {
        s->last_reset_cause = payload[8];
        s->alarm_limit_dc = (int16_t)get_u16_le(&payload[10]);
    }
    return true;
}

/* ---------------- one record ---------------- */

bool ss_record_build(uint8_t slot[SS_SLOT_SIZE], uint16_t version, uint32_t seq,
                     const uint8_t *payload, uint16_t len)
{
    uint32_t crc;

    if (len > SS_MAX_PAYLOAD) {
        return false;
    }
    memset(slot, 0xFF, SS_SLOT_SIZE);
    memcpy(&slot[0], k_magic, sizeof(k_magic));
    put_u16_le(&slot[4], version);
    put_u16_le(&slot[6], len);
    put_u32_le(&slot[8], seq);
    if (len > 0u) {
        memcpy(&slot[SS_HEADER_SIZE], payload, len);
    }
    crc = crc32_ieee(slot, SS_HEADER_SIZE + (size_t)len);
    put_u32_le(&slot[SS_HEADER_SIZE + len], crc);
    return true;
}

bool ss_record_parse(const uint8_t slot[SS_SLOT_SIZE], ss_record_t *rec)
{
    uint16_t len;

    if (memcmp(slot, k_magic, sizeof(k_magic)) != 0) {
        return false;
    }
    len = get_u16_le(&slot[6]);
    if (len > SS_MAX_PAYLOAD) {     /* before len is used for anything */
        return false;
    }
    if (crc32_ieee(slot, SS_HEADER_SIZE + (size_t)len) != get_u32_le(&slot[SS_HEADER_SIZE + len])) {
        return false;
    }
    rec->version = get_u16_le(&slot[4]);
    rec->len = len;
    rec->seq = get_u32_le(&slot[8]);
    rec->payload = &slot[SS_HEADER_SIZE];
    return true;
}

/* ---------------- the store ---------------- */

static uint32_t slots_per_sector(const flash_ops_t *ops)
{
    return ops->sector_size / SS_SLOT_SIZE;
}

static bool slot_is_blank(const uint8_t slot[SS_SLOT_SIZE])
{
    uint32_t i;

    for (i = 0; i < SS_SLOT_SIZE; i++) {
        if (slot[i] != 0xFFu) {
            return false;
        }
    }
    return true;
}

ss_result_t ss_load(settings_store_t *st, const flash_ops_t *ops)
{
    uint8_t slot[SS_SLOT_SIZE];
    uint32_t per_sector = slots_per_sector(ops);
    uint32_t sector;
    uint32_t i;
    bool found = false;
    uint32_t best_sector = 0;
    uint32_t next_in_sector0 = 0;
    uint32_t next_in_best = 0;

    st->ops = ops;
    settings_defaults(&st->current);
    st->seq = 0;
    st->sector = 0;
    st->next_slot = 0;

    for (sector = 0; sector < ops->sector_count; sector++) {
        uint32_t next_free = 0;     /* one past the last used slot in this sector */
        bool best_here = false;

        for (i = 0; i < per_sector; i++) {
            ss_record_t rec;
            settings_t s;

            if (ops->read(ops->ctx, sector, i * SS_SLOT_SIZE, slot, SS_SLOT_SIZE) != 0) {
                settings_defaults(&st->current);
                st->seq = 0;
                return SS_ERR_FLASH;
            }
            if (slot_is_blank(slot)) {
                continue;
            }
            next_free = i + 1u;
            if (ss_record_parse(slot, &rec) && settings_decode(rec.version, rec.payload, rec.len, &s)
                && (!found || rec.seq > st->seq)) {
                found = true;
                st->current = s;
                st->seq = rec.seq;
                best_sector = sector;
                best_here = true;
            }
        }
        if (sector == 0u) {
            next_in_sector0 = next_free;
        }
        if (best_here) {
            next_in_best = next_free;
        }
    }

    if (!found) {
        st->sector = 0;
        st->next_slot = next_in_sector0;
        return SS_DEFAULTS;
    }
    st->sector = best_sector;
    st->next_slot = next_in_best;
    return SS_OK;
}

ss_result_t ss_save(settings_store_t *st, const settings_t *s)
{
    const flash_ops_t *ops = st->ops;
    uint8_t payload[SETTINGS_V2_LEN];
    uint8_t slot[SS_SLOT_SIZE];
    uint32_t seq = st->seq + 1u;
    int rc;

    settings_encode(s, payload);
    (void)ss_record_build(slot, SETTINGS_VERSION_2, seq, payload, SETTINGS_V2_LEN);

    if (st->next_slot >= slots_per_sector(ops)) {
        uint32_t next = (st->sector + 1u) % ops->sector_count;

        if (ops->erase_sector(ops->ctx, next) != 0) {
            return SS_ERR_FLASH;    /* nothing changed: the next save tries again */
        }
        st->sector = next;
        st->next_slot = 0;
    }

    rc = ops->program(ops->ctx, st->sector, st->next_slot * SS_SLOT_SIZE, slot, SS_SLOT_SIZE);
    st->next_slot = st->next_slot + 1u;     /* spent, whatever happened */
    st->seq = seq;
    if (rc != 0) {
        return SS_ERR_FLASH;
    }
    st->current = *s;
    return SS_OK;
}
