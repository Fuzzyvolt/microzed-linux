/*
 * fake_flash.c - flash rules in RAM for kata 16. Given. See fake_flash.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fake_flash.h"

static uint32_t words_per_sector(const fake_flash_t *f)
{
    return f->ops.sector_size / SS_FLASH_WORD;
}

static int rule_broken(fake_flash_t *f, const char *what, uint32_t sector, uint32_t offset, uint32_t len)
{
    f->violations++;
    printf("  FLASH RULE BROKEN: %s (sector %u, offset 0x%X, length %u)\n",
           what, (unsigned int)sector, (unsigned int)offset, (unsigned int)len);
    fflush(stdout);
    return -1;
}

static bool range_ok(const fake_flash_t *f, uint32_t sector, uint32_t offset, uint32_t len)
{
    return sector < f->ops.sector_count && offset <= f->ops.sector_size
           && len <= f->ops.sector_size - offset;
}

static int fake_erase(void *ctx, uint32_t sector)
{
    fake_flash_t *f = ctx;
    uint32_t first_word;

    if (!f->powered) {
        return -1;
    }
    if (sector >= f->ops.sector_count) {
        return rule_broken(f, "erase of a sector that doesn't exist", sector, 0, 0);
    }
    memset(&f->mem[sector * f->ops.sector_size], 0xFF, f->ops.sector_size);
    first_word = sector * words_per_sector(f);
    memset(&f->word_programmed[first_word], 0, words_per_sector(f) * sizeof(bool));
    f->erase_count[sector]++;
    return 0;
}

static int fake_program(void *ctx, uint32_t sector, uint32_t offset, const uint8_t *data, uint32_t len)
{
    fake_flash_t *f = ctx;
    uint8_t *dst;
    uint32_t first_word;
    uint32_t i;

    if (!f->powered) {
        return -1;
    }
    f->program_calls++;
    if (len == 0u || offset % SS_FLASH_WORD != 0u || len % SS_FLASH_WORD != 0u) {
        return rule_broken(f, "program of a partial 32-byte flash word", sector, offset, len);
    }
    if (!range_ok(f, sector, offset, len)) {
        return rule_broken(f, "program outside the flash", sector, offset, len);
    }

    dst = &f->mem[sector * f->ops.sector_size + offset];
    first_word = (sector * f->ops.sector_size + offset) / SS_FLASH_WORD;
    for (i = 0; i < len / SS_FLASH_WORD; i++) {
        if (f->word_programmed[first_word + i]) {
            return rule_broken(f, "flash word programmed twice without an erase", sector,
                               offset + i * SS_FLASH_WORD, SS_FLASH_WORD);
        }
    }
    for (i = 0; i < len; i++) {
        if ((dst[i] & data[i]) != data[i]) {
            return rule_broken(f, "program would turn a 0 bit back into 1", sector, offset + i, 1);
        }
    }

    for (i = 0; i < len; i++) {
        if (f->cut_budget == 0) {           /* the power fails here */
            if (f->cut_loses_power) {
                f->powered = false;
            }
            f->cut_budget = -1;
            return -1;
        }
        if (f->cut_budget > 0) {
            f->cut_budget--;
        }
        f->word_programmed[first_word + i / SS_FLASH_WORD] = true;
        dst[i] = (uint8_t)(dst[i] & data[i]);     /* programming only clears bits */
    }
    if (f->late_error) {
        f->late_error = false;
        return -1;
    }
    return 0;
}

static int fake_read(void *ctx, uint32_t sector, uint32_t offset, uint8_t *data, uint32_t len)
{
    fake_flash_t *f = ctx;

    if (!f->powered || f->fail_reads) {
        return -1;
    }
    if (!range_ok(f, sector, offset, len)) {
        return rule_broken(f, "read outside the flash", sector, offset, len);
    }
    memcpy(data, &f->mem[sector * f->ops.sector_size + offset], len);
    return 0;
}

void fake_flash_init(fake_flash_t *f, uint32_t sector_count, uint32_t sector_size)
{
    size_t bytes = (size_t)sector_count * sector_size;

    memset(f, 0, sizeof(*f));
    f->ops.ctx = f;
    f->ops.sector_size = sector_size;
    f->ops.sector_count = sector_count;
    f->ops.erase_sector = fake_erase;
    f->ops.program = fake_program;
    f->ops.read = fake_read;
    f->mem = malloc(bytes);
    memset(f->mem, 0xFF, bytes);
    f->word_programmed = calloc(bytes / SS_FLASH_WORD, sizeof(bool));
    f->cut_budget = -1;
    f->powered = true;
}

void fake_flash_free(fake_flash_t *f)
{
    free(f->mem);
    free(f->word_programmed);
    f->mem = NULL;
    f->word_programmed = NULL;
}

void fake_flash_power_on(fake_flash_t *f)
{
    f->powered = true;
    f->cut_budget = -1;
    f->late_error = false;
}

void fake_flash_poke(fake_flash_t *f, uint32_t sector, uint32_t offset, const uint8_t *data, uint32_t len)
{
    uint32_t start = sector * f->ops.sector_size + offset;
    uint32_t w;
    uint32_t i;

    memcpy(&f->mem[start], data, len);
    for (w = start / SS_FLASH_WORD; w <= (start + len - 1u) / SS_FLASH_WORD; w++) {
        bool blank = true;

        for (i = 0; i < SS_FLASH_WORD; i++) {
            if (f->mem[w * SS_FLASH_WORD + i] != 0xFFu) {
                blank = false;
            }
        }
        f->word_programmed[w] = !blank;
    }
}

const uint8_t *fake_flash_at(const fake_flash_t *f, uint32_t sector, uint32_t offset)
{
    return &f->mem[sector * f->ops.sector_size + offset];
}
