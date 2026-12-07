/*
 * Tests for kata 16 - settings in flash. Do not edit; fix exercise.c instead.
 *
 * Most tests use a small fake flash: 2 sectors of 256 bytes, so 4 record
 * slots per sector, and a sector fills after 4 saves. The real STM32 sector
 * holds 2048 slots; the logic is the same.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "fake_flash.h"
#include "settings_store.h"

#define SMALL_SECTOR    256u
#define SLOTS_SMALL     (SMALL_SECTOR / SS_SLOT_SIZE)       /* 4 */

/* ---------------- helpers ---------------- */

static bool settings_equal(const settings_t *a, const settings_t *b)
{
    return a->boot_count == b->boot_count && a->sample_period_ms == b->sample_period_ms
           && a->led_brightness == b->led_brightness && a->flags == b->flags
           && a->last_reset_cause == b->last_reset_cause && a->alarm_limit_dc == b->alarm_limit_dc;
}

/* Settings that differ from the defaults in every field, numbered by n. */
static settings_t settings_n(uint32_t n)
{
    settings_t s;

    s.boot_count = n;
    s.sample_period_ms = (uint16_t)(100u + n);
    s.led_brightness = (uint8_t)(n & 0x7Fu);
    s.flags = 0xA5;
    s.last_reset_cause = 3;
    s.alarm_limit_dc = -400;
    return s;
}

static const char *result_name(ss_result_t r)
{
    switch (r) {
    case SS_OK:        return "SS_OK";
    case SS_DEFAULTS:  return "SS_DEFAULTS";
    case SS_ERR_FLASH: return "SS_ERR_FLASH";
    default:           return "(unknown value)";
    }
}

static void expect_result(const char *what, ss_result_t expected, ss_result_t actual)
{
    char name[200];

    snprintf(name, sizeof(name), "%s -> %s (got %s)", what, result_name(expected), result_name(actual));
    check_int(name, (long)expected, (long)actual);
}

static void expect_rules_kept(const fake_flash_t *f, const char *what)
{
    char name[200];

    snprintf(name, sizeof(name), "%s: no flash rule broken", what);
    check_int(name, 0, (long)f->violations);
}

/* A fresh ss_load, as after a reboot. Returns what it loaded in *out. */
static ss_result_t reboot_and_load(fake_flash_t *f, settings_store_t *st)
{
    fake_flash_power_on(f);
    memset(st, 0xEE, sizeof(*st));
    return ss_load(st, &f->ops);
}

/* Save n settings in a row, settings_n(first) .. settings_n(first + n - 1). */
static void save_many(settings_store_t *st, uint32_t first, uint32_t n)
{
    uint32_t i;

    for (i = 0; i < n; i++) {
        settings_t s = settings_n(first + i);
        (void)ss_save(st, &s);
    }
}

/* Parse the record in a fake flash slot with the test's own code. */
static uint32_t seq_in_slot(const fake_flash_t *f, uint32_t sector, uint32_t slot)
{
    const uint8_t *p = fake_flash_at(f, sector, slot * SS_SLOT_SIZE);

    if (memcmp(p, "SETT", 4) != 0) {
        return 0;
    }
    return get_u32_le(&p[8]);
}

/* A v1 record built by the test itself (not with your code). */
static void make_v1_record(uint8_t slot[SS_SLOT_SIZE], uint32_t seq, uint32_t boot_count,
                           uint16_t period, uint8_t brightness, uint8_t flags)
{
    memset(slot, 0xFF, SS_SLOT_SIZE);
    memcpy(slot, "SETT", 4);
    put_u16_le(&slot[4], SETTINGS_VERSION_1);
    put_u16_le(&slot[6], SETTINGS_V1_LEN);
    put_u32_le(&slot[8], seq);
    put_u32_le(&slot[12], boot_count);
    put_u16_le(&slot[16], period);
    slot[18] = brightness;
    slot[19] = flags;
    put_u32_le(&slot[20], crc32_ieee(slot, 20));
}

/* ---------------- one record ---------------- */

static void test_record_build(void)
{
    uint8_t slot[SS_SLOT_SIZE];
    uint8_t payload[SS_MAX_PAYLOAD + 1u];
    uint8_t expected[SS_SLOT_SIZE];
    uint32_t i;

    check_section("ss_record_build: the layout, byte by byte");
    for (i = 0; i < sizeof(payload); i++) {
        payload[i] = (uint8_t)(0x80u + i);
    }
    memset(expected, 0xFF, sizeof(expected));
    memcpy(expected, "SETT", 4);
    expected[4] = 0x02; expected[5] = 0x00;                     /* version 2 */
    expected[6] = 0x0C; expected[7] = 0x00;                     /* len 12 */
    expected[8] = 0x04; expected[9] = 0x03; expected[10] = 0x02; expected[11] = 0x01;
    memcpy(&expected[12], payload, 12);
    put_u32_le(&expected[24], crc32_ieee(expected, 24));

    memset(slot, 0x00, sizeof(slot));
    check_true("v2, seq 0x01020304, 12 payload bytes: built",
               ss_record_build(slot, 2, 0x01020304u, payload, 12));
    check_bytes("header, payload, CRC-32 at 24..27, then 0xFF", expected, slot, SS_SLOT_SIZE);

    check_true("48 bytes (SS_MAX_PAYLOAD): built", ss_record_build(slot, 2, 7, payload, SS_MAX_PAYLOAD));
    check_u32("48 bytes: CRC in the last 4 bytes of the slot", crc32_ieee(slot, SS_SLOT_SIZE - 4u),
              get_u32_le(&slot[SS_SLOT_SIZE - 4u]));

    memset(slot, 0x00, sizeof(slot));
    check_false("49 bytes: too big for a slot", ss_record_build(slot, 2, 7, payload, SS_MAX_PAYLOAD + 1u));
    check_u8("49 bytes: slot untouched", 0x00, slot[0]);
}

/* Parse a heap copy of exactly one slot, so reads past it are reported. */
static bool parse_exact(const uint8_t src[SS_SLOT_SIZE], ss_record_t *rec)
{
    uint8_t *slot = malloc(SS_SLOT_SIZE);
    bool ok;

    memcpy(slot, src, SS_SLOT_SIZE);
    ok = ss_record_parse(slot, rec);
    if (ok) {       /* the payload pointer must point into the slot, not a copy */
        rec->payload = (rec->payload == &slot[SS_HEADER_SIZE]) ? &src[SS_HEADER_SIZE] : NULL;
    }
    free(slot);
    return ok;
}

static void test_record_parse(void)
{
    uint8_t good[SS_SLOT_SIZE];
    uint8_t bad[SS_SLOT_SIZE];
    uint8_t payload[SETTINGS_V2_LEN] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
    ss_record_t rec;

    check_section("ss_record_parse: valid, blank, torn, corrupted");
    make_v1_record(good, 41, 1000, 500, 20, 1);
    memset(&rec, 0, sizeof(rec));
    check_true("a v1 record built by the test", parse_exact(good, &rec));
    check_int("version", 1, rec.version);
    check_int("len", SETTINGS_V1_LEN, rec.len);
    check_u32("seq", 41, rec.seq);
    check_true("payload points at slot + 12", rec.payload == &good[SS_HEADER_SIZE]);

    (void)ss_record_build(good, 2, 9, payload, 0);
    check_true("a record with 0 payload bytes", parse_exact(good, &rec));

    memset(bad, 0xFF, sizeof(bad));
    check_false("blank slot (all 0xFF)", parse_exact(bad, &rec));

    make_v1_record(good, 41, 1000, 500, 20, 1);
    memcpy(bad, good, sizeof(bad));
    bad[0] = 'X';
    check_false("wrong magic", parse_exact(bad, &rec));

    memcpy(bad, good, sizeof(bad));
    memset(&bad[13], 0xFF, SS_SLOT_SIZE - 13u);
    check_false("torn: power failed after 13 bytes", parse_exact(bad, &rec));

    memcpy(bad, good, sizeof(bad));
    bad[9] = (uint8_t)(bad[9] ^ 0x01u);
    check_false("seq byte changed (the CRC covers the header)", parse_exact(bad, &rec));

    memcpy(bad, good, sizeof(bad));
    bad[17] = (uint8_t)(bad[17] ^ 0x10u);
    check_false("payload bit flipped", parse_exact(bad, &rec));

    memcpy(bad, good, sizeof(bad));
    bad[21] = (uint8_t)(bad[21] ^ 0x01u);
    check_false("CRC byte changed", parse_exact(bad, &rec));

    memcpy(bad, good, sizeof(bad));
    put_u16_le(&bad[6], 49);
    check_false("len 49 (one more than fits)", parse_exact(bad, &rec));

    memcpy(bad, good, sizeof(bad));
    put_u16_le(&bad[6], 200);
    check_false("len 200: rejected before it is used", parse_exact(bad, &rec));
}

/* ---------------- migration ---------------- */

static void test_decode(void)
{
    settings_t in = settings_n(77);
    settings_t out;
    settings_t defaults;
    uint8_t payload[SETTINGS_V2_LEN];
    uint8_t v1[SETTINGS_V1_LEN] = { 0x10, 0x27, 0x00, 0x00, 0xF4, 0x01, 20, 0x81 };

    check_section("settings_decode: v2, and v1 migrated to v2");
    settings_defaults(&defaults);
    settings_encode(&in, payload);
    memset(&out, 0, sizeof(out));
    check_true("v2 payload decoded", settings_decode(2, payload, SETTINGS_V2_LEN, &out));
    check_true("v2: all fields back, alarm_limit_dc -400 included", settings_equal(&in, &out));

    memset(&out, 0, sizeof(out));
    check_true("v1 payload decoded", settings_decode(1, v1, SETTINGS_V1_LEN, &out));
    check_u32("v1: boot_count 10000", 10000u, out.boot_count);
    check_int("v1: sample_period_ms 500", 500, out.sample_period_ms);
    check_int("v1: led_brightness 20", 20, out.led_brightness);
    check_int("v1: flags 0x81", 0x81, out.flags);
    check_int("v1: last_reset_cause = its default", defaults.last_reset_cause, out.last_reset_cause);
    check_int("v1: alarm_limit_dc = its default 850, not 0", defaults.alarm_limit_dc, out.alarm_limit_dc);

    check_false("v1 with 12 bytes", settings_decode(1, payload, SETTINGS_V2_LEN, &out));
    check_false("v2 with 8 bytes", settings_decode(2, payload, SETTINGS_V1_LEN, &out));
    check_false("version 3 (newer firmware wrote it)", settings_decode(3, payload, SETTINGS_V2_LEN, &out));
    check_false("version 0", settings_decode(0, payload, SETTINGS_V2_LEN, &out));
}

/* ---------------- the store ---------------- */

static void test_blank_and_first_save(void)
{
    fake_flash_t f;
    settings_store_t st;
    settings_t defaults;
    settings_t s = settings_n(1);

    check_section("blank flash, first save");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    settings_defaults(&defaults);

    expect_result("load on a blank chip", SS_DEFAULTS, reboot_and_load(&f, &st));
    check_true("blank: current = the defaults", settings_equal(&defaults, &st.current));
    check_u32("blank: seq 0", 0, st.seq);
    check_int("blank: load didn't erase", 0, (long)(f.erase_count[0] + f.erase_count[1]));
    check_int("blank: load didn't program", 0, (long)f.program_calls);

    expect_result("first save", SS_OK, ss_save(&st, &s));
    check_u32("first record: sector 0, slot 0, seq 1", 1, seq_in_slot(&f, 0, 0));
    check_int("first save on a blank chip needs no erase", 0, (long)(f.erase_count[0] + f.erase_count[1]));
    expect_result("load after a reboot", SS_OK, reboot_and_load(&f, &st));
    check_true("the saved settings came back", settings_equal(&s, &st.current));
    expect_rules_kept(&f, "blank and first save");
    fake_flash_free(&f);
}

static void test_newest_wins(void)
{
    fake_flash_t f;
    settings_store_t st;

    check_section("append: the newest record wins, no erase until full");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    (void)reboot_and_load(&f, &st);
    save_many(&st, 1, 3);
    check_u32("save 2 went to slot 1", 2, seq_in_slot(&f, 0, 1));
    check_u32("save 3 went to slot 2", 3, seq_in_slot(&f, 0, 2));
    check_int("3 saves, 0 erases", 0, (long)(f.erase_count[0] + f.erase_count[1]));
    expect_result("load", SS_OK, reboot_and_load(&f, &st));
    check_u32("boot_count of the newest (3)", 3, st.current.boot_count);
    check_u32("seq of the newest", 3, st.seq);
    check_u32("next slot after a reload: 3", 3, st.next_slot);
    expect_rules_kept(&f, "newest wins");
    fake_flash_free(&f);
}

static void test_ping_pong(void)
{
    fake_flash_t f;
    settings_store_t st;
    uint32_t total;

    check_section("sector full: erase the other one, ping-pong, even wear");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    (void)reboot_and_load(&f, &st);
    save_many(&st, 1, SLOTS_SMALL);                 /* sector 0 full */
    check_int("4 saves fill sector 0, still no erase", 0, (long)(f.erase_count[0] + f.erase_count[1]));
    save_many(&st, 5, 1);
    check_int("5th save erased sector 1 once", 1, (long)f.erase_count[1]);
    check_int("5th save didn't erase sector 0 (it holds the last good record)", 0, (long)f.erase_count[0]);
    check_u32("5th record at sector 1, slot 0", 5, seq_in_slot(&f, 1, 0));
    expect_result("load", SS_OK, reboot_and_load(&f, &st));
    check_u32("load: boot_count 5 from sector 1", 5, st.current.boot_count);

    save_many(&st, 6, 4);                           /* 6..8 fill sector 1, 9 wraps to sector 0 */
    check_u32("9th record back in sector 0, slot 0", 9, seq_in_slot(&f, 0, 0));
    expect_result("load after the wrap", SS_OK, reboot_and_load(&f, &st));
    check_u32("load: 9 wins over 6, 7, 8 that come after it in sector 1 (seq, not position)",
              9, st.current.boot_count);

    save_many(&st, 10, 20);                         /* 29 saves in all */
    total = f.erase_count[0] + f.erase_count[1];
    check_int("29 saves, 4 slots a sector: 7 erases in all", 7, (long)total);
    check_true("wear is even: the two erase counts differ by at most 1",
               f.erase_count[0] + 1u >= f.erase_count[1] && f.erase_count[1] + 1u >= f.erase_count[0]);
    expect_result("load", SS_OK, reboot_and_load(&f, &st));
    check_u32("load: boot_count 29", 29, st.current.boot_count);
    expect_rules_kept(&f, "ping-pong");
    fake_flash_free(&f);
}

/*
 * The record is 28 bytes: 12 header, 12 payload, 4 CRC. A cut before byte
 * 28 tears it. A cut after that (40) comes after the CRC: the record is
 * complete, even though program() reported a failure.
 */
static void test_power_cut(void)
{
    static const struct {
        long cut;
        uint32_t loads;     /* boot_count after the reboot */
    } cases[] = { { 1, 100 }, { 11, 100 }, { 20, 100 }, { 27, 100 }, { 40, 200 } };
    size_t k;

    check_section("power cut in the middle of a record");
    for (k = 0; k < sizeof(cases) / sizeof(cases[0]); k++) {
        fake_flash_t f;
        settings_store_t st;
        settings_t a = settings_n(100);
        settings_t b = settings_n(200);
        settings_t c = settings_n(300);
        long cut = cases[k].cut;
        char what[160];

        fake_flash_init(&f, 2, SMALL_SECTOR);
        (void)reboot_and_load(&f, &st);
        (void)ss_save(&st, &a);
        f.cut_budget = cut;
        f.cut_loses_power = true;
        snprintf(what, sizeof(what), "cut after %ld bytes: the save reports it", cut);
        expect_result(what, SS_ERR_FLASH, ss_save(&st, &b));

        snprintf(what, sizeof(what), "cut after %ld bytes: reboot", cut);
        expect_result(what, SS_OK, reboot_and_load(&f, &st));
        if (cases[k].loads == 100u) {
            snprintf(what, sizeof(what), "cut after %ld bytes: torn, the previous settings load (100)", cut);
        } else {
            snprintf(what, sizeof(what), "cut after %ld bytes: the CRC was written, the new settings load (200)", cut);
        }
        check_u32(what, cases[k].loads, st.current.boot_count);

        snprintf(what, sizeof(what), "cut after %ld bytes: the next save works", cut);
        expect_result(what, SS_OK, ss_save(&st, &c));
        snprintf(what, sizeof(what), "cut after %ld bytes: it went to slot 2, after the cut one", cut);
        check_u32(what, st.seq, seq_in_slot(&f, 0, 2));
        (void)reboot_and_load(&f, &st);
        snprintf(what, sizeof(what), "cut after %ld bytes: load after that gives 300", cut);
        check_u32(what, 300, st.current.boot_count);
        snprintf(what, sizeof(what), "cut after %ld bytes", cut);
        expect_rules_kept(&f, what);
        fake_flash_free(&f);
    }
}

static void test_late_error(void)
{
    fake_flash_t f;
    settings_store_t st;
    settings_t a = settings_n(1);
    settings_t b = settings_n(2);
    settings_t c = settings_n(3);

    check_section("program reports an error after writing everything (no reboot)");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    (void)reboot_and_load(&f, &st);
    (void)ss_save(&st, &a);
    f.late_error = true;
    expect_result("save B, error reported", SS_ERR_FLASH, ss_save(&st, &b));
    check_true("store keeps A as current (B was not confirmed)", settings_equal(&a, &st.current));
    expect_result("save C right after, same store", SS_OK, ss_save(&st, &c));
    check_u32("C went to slot 2: slot 1 is spent", 3, seq_in_slot(&f, 0, 2));
    (void)reboot_and_load(&f, &st);
    check_u32("load gives C, not the complete-but-failed B (C has the higher seq)", 3, st.current.boot_count);
    expect_rules_kept(&f, "late error");
    fake_flash_free(&f);
}

static void test_cut_during_compaction(void)
{
    fake_flash_t f;
    settings_store_t st;
    settings_t s = settings_n(50);

    check_section("power cut while moving to the other sector");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    (void)reboot_and_load(&f, &st);
    save_many(&st, 1, SLOTS_SMALL);                 /* sector 0 full, newest = 4 */
    f.cut_budget = 10;
    f.cut_loses_power = true;
    expect_result("save 5: sector 1 erased, then the power fails", SS_ERR_FLASH, ss_save(&st, &s));
    expect_result("reboot", SS_OK, reboot_and_load(&f, &st));
    check_u32("record 4 in the full sector 0 still loads", 4, st.current.boot_count);
    expect_result("next save", SS_OK, ss_save(&st, &s));
    (void)reboot_and_load(&f, &st);
    check_u32("load gives it", 50, st.current.boot_count);
    expect_rules_kept(&f, "cut during compaction");
    fake_flash_free(&f);
}

static void test_one_sector(void)
{
    fake_flash_t f;
    settings_store_t st;
    settings_t s = settings_n(9);

    check_section("one sector only: works, but a cut right after the erase loses everything");
    fake_flash_init(&f, 1, SMALL_SECTOR);
    (void)reboot_and_load(&f, &st);
    save_many(&st, 1, SLOTS_SMALL + 1u);
    check_int("5th save erased the only sector", 1, (long)f.erase_count[0]);
    expect_result("load", SS_OK, reboot_and_load(&f, &st));
    check_u32("load: 5", 5, st.current.boot_count);

    save_many(&st, 6, SLOTS_SMALL - 1u);            /* full again */
    f.cut_budget = 5;
    f.cut_loses_power = true;
    (void)ss_save(&st, &s);
    expect_result("cut after the erase: nothing valid is left", SS_DEFAULTS, reboot_and_load(&f, &st));
    expect_rules_kept(&f, "one sector");
    fake_flash_free(&f);
}

static void test_corrupted_newest(void)
{
    fake_flash_t f;
    settings_store_t st;
    uint8_t zero = 0x00;

    check_section("the newest record is corrupted later (a bit flipped in flash)");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    (void)reboot_and_load(&f, &st);
    save_many(&st, 1, 3);
    fake_flash_poke(&f, 0, 2u * SS_SLOT_SIZE + 16u, &zero, 1);    /* record 3's sample_period_ms */
    expect_result("load", SS_OK, reboot_and_load(&f, &st));
    check_u32("load falls back to record 2", 2, st.current.boot_count);
    check_u32("next slot is 3, after the bad record, not 2", 3, st.next_slot);
    save_many(&st, 4, 1);
    check_u32("record 4 is in slot 3", 3, seq_in_slot(&f, 0, 3));
    expect_rules_kept(&f, "corrupted newest");
    fake_flash_free(&f);
}

static void test_migration_on_load(void)
{
    fake_flash_t f;
    settings_store_t st;
    uint8_t slot[SS_SLOT_SIZE];
    settings_t s;
    const uint8_t *rec;

    check_section("firmware update: a v1 record in flash, v2 firmware");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    make_v1_record(slot, 41, 1234, 250, 75, 0x01);
    fake_flash_poke(&f, 0, 0, slot, SS_SLOT_SIZE);
    expect_result("load the v1 record", SS_OK, reboot_and_load(&f, &st));
    check_u32("boot_count 1234 kept", 1234, st.current.boot_count);
    check_int("sample_period_ms 250 kept", 250, st.current.sample_period_ms);
    check_int("alarm_limit_dc gets its default 850", 850, st.current.alarm_limit_dc);
    check_u32("seq 41", 41, st.seq);

    s = st.current;
    s.boot_count++;
    expect_result("save", SS_OK, ss_save(&st, &s));
    rec = fake_flash_at(&f, 0, SS_SLOT_SIZE);
    check_u32("new record has seq 42", 42, get_u32_le(&rec[8]));
    check_int("new record is version 2", 2, get_u16_le(&rec[4]));
    (void)reboot_and_load(&f, &st);
    check_u32("load: 1235", 1235, st.current.boot_count);
    expect_rules_kept(&f, "migration");
    fake_flash_free(&f);
}

static void test_junk(void)
{
    fake_flash_t f;
    settings_store_t st;
    uint8_t junk[SS_SLOT_SIZE];
    settings_t s = settings_n(7);
    uint32_t i;

    check_section("junk in the sector (old firmware left data there)");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    for (i = 0; i < SS_SLOT_SIZE; i++) {
        junk[i] = (uint8_t)(i * 37u);
    }
    fake_flash_poke(&f, 0, 0, junk, SS_SLOT_SIZE);
    fake_flash_poke(&f, 0, SS_SLOT_SIZE, junk, SS_SLOT_SIZE);
    fake_flash_poke(&f, 0, 2u * SS_SLOT_SIZE, junk, SS_SLOT_SIZE);
    /* slot 3: first flash word blank, second one junk */
    fake_flash_poke(&f, 0, 3u * SS_SLOT_SIZE + SS_FLASH_WORD, junk, SS_FLASH_WORD);

    expect_result("load", SS_DEFAULTS, reboot_and_load(&f, &st));
    expect_result("save", SS_OK, ss_save(&st, &s));
    expect_rules_kept(&f, "junk: slot 3 starts with 0xFF but is not blank");
    expect_result("load", SS_OK, reboot_and_load(&f, &st));
    check_u32("load: the new record", 7, st.current.boot_count);
    fake_flash_free(&f);
}

static void test_read_error(void)
{
    fake_flash_t f;
    settings_store_t st;
    settings_t s = settings_n(5);
    settings_t defaults;

    check_section("a read error");
    fake_flash_init(&f, 2, SMALL_SECTOR);
    settings_defaults(&defaults);
    (void)reboot_and_load(&f, &st);
    (void)ss_save(&st, &s);
    f.fail_reads = true;
    expect_result("load with every read failing", SS_ERR_FLASH, reboot_and_load(&f, &st));
    check_true("current = the defaults", settings_equal(&defaults, &st.current));
    fake_flash_free(&f);
}

int main(void)
{
    printf("Kata 16 - settings in flash\n");
    test_record_build();
    test_record_parse();
    test_decode();
    test_blank_and_first_save();
    test_newest_wins();
    test_ping_pong();
    test_power_cut();
    test_late_error();
    test_cut_during_compaction();
    test_one_sector();
    test_corrupted_newest();
    test_migration_on_load();
    test_junk();
    test_read_error();
    return check_summary();
}
