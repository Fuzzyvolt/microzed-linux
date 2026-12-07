/*
 * fake_flash.h - a flash memory in RAM that enforces the real rules, for
 * the tests of kata 16. Given: read it, don't change it.
 *
 * What it checks on every call (like the STM32H7 would, but louder):
 *   - program: offset and length are whole 32-byte flash words, inside the
 *     sector; no flash word is programmed twice without an erase; no bit
 *     goes from 0 back to 1.
 *   - erase / read: the sector and range exist.
 * Each broken rule prints a "FLASH RULE BROKEN" line, is counted in
 * 'violations', and the call returns -1 without changing anything.
 *
 * What the tests can make it do:
 *   - cut_budget = N: after N more programmed bytes, the power fails. The
 *     record being written is torn: its first bytes are new, the rest
 *     still 0xFF. With cut_loses_power, every later call fails until
 *     fake_flash_power_on() (the "reboot").
 *   - late_error: the next program writes all its bytes, then reports an
 *     error anyway (as a status flag can, on a real chip).
 *   - fail_reads: every read fails.
 */
#ifndef FAKE_FLASH_H
#define FAKE_FLASH_H

#include <stdbool.h>
#include <stdint.h>

#include "settings_store.h"

#define FAKE_MAX_SECTORS 4u

typedef struct {
    flash_ops_t ops;            /* give &fake.ops to ss_load */
    uint8_t *mem;               /* sector_count * sector_size bytes */
    bool *word_programmed;      /* one flag per 32-byte flash word */
    uint32_t erase_count[FAKE_MAX_SECTORS];
    uint32_t program_calls;
    uint32_t violations;
    long cut_budget;            /* -1: no power cut planned */
    bool cut_loses_power;
    bool powered;
    bool late_error;
    bool fail_reads;
} fake_flash_t;

/* A new, fully erased chip. */
void fake_flash_init(fake_flash_t *f, uint32_t sector_count, uint32_t sector_size);
void fake_flash_free(fake_flash_t *f);

/* The power comes back, the planned cut is cleared. Flash content stays. */
void fake_flash_power_on(fake_flash_t *f);

/* Test only: put any bytes in the flash, bypassing the rules. Flash words
 * that end up not all 0xFF count as programmed. */
void fake_flash_poke(fake_flash_t *f, uint32_t sector, uint32_t offset, const uint8_t *data, uint32_t len);

/* Test only: a pointer to the flash content. */
const uint8_t *fake_flash_at(const fake_flash_t *f, uint32_t sector, uint32_t offset);

#endif /* FAKE_FLASH_H */
