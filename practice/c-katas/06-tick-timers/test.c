/*
 * Tests for kata 06 - tick timers. Do not edit; fix exercise.c instead.
 * The test moves the fake clock with fake_tick_set() / fake_tick_advance().
 */
#include <stdio.h>

#include "check.h"
#include "fake_hal.h"
#include "timers.h"

/* Set the clock to 'ms', call every_500ms, and check the answer. */
static void expect_every(every_t *timer, uint32_t ms, bool expected, const char *what)
{
    char name[120];
    bool actual;

    fake_tick_set(ms);
    actual = every_500ms(timer);
    snprintf(name, sizeof(name), "every_500ms at tick 0x%08X (%s)", (unsigned int)ms, what);
    if (expected) {
        check_true(name, actual);
    } else {
        check_false(name, actual);
    }
}

static void test_every_basic(void)
{
    every_t timer;

    check_section("every_500ms: basic schedule, started at tick 1000");
    fake_tick_set(1000);
    every_init(&timer);

    expect_every(&timer, 1000, false, "right after init");
    expect_every(&timer, 1499, false, "1 ms before the deadline");
    expect_every(&timer, 1500, true, "deadline 1500");
    expect_every(&timer, 1501, false, "only once per deadline");
    expect_every(&timer, 1999, false, "before the next deadline");
    expect_every(&timer, 2000, true, "deadline 2000");
}

static void test_every_no_drift(void)
{
    every_t timer;

    check_section("every_500ms: a late check does not shift the schedule");
    fake_tick_set(0);
    every_init(&timer);

    expect_every(&timer, 600, true, "checked 100 ms late for deadline 500");
    expect_every(&timer, 999, false, "next deadline is still 1000, not 1100");
    expect_every(&timer, 1000, true, "deadline 1000");
}

static void test_every_wrap(void)
{
    every_t timer;

    check_section("every_500ms across the wrap (started at 0xFFFFFFF0 = 16 ms before wrap)");
    fake_tick_set(0xFFFFFFF0u);
    every_init(&timer);

    expect_every(&timer, 0xFFFFFFF5u, false, "5 ms after init: 'now >= start + 500' fails here");
    expect_every(&timer, 0x00000005u, false, "21 ms after init, just after the wrap");
    expect_every(&timer, 0x000001E3u, false, "499 ms after init");
    expect_every(&timer, 0x000001E4u, true, "500 ms after init");
    expect_every(&timer, 0x000003D8u, true, "1000 ms after init");
}

/* Set the clock, feed one raw value, check the stable value. */
static void expect_debounce(debounce_t *db, uint32_t ms, bool raw, bool expected, const char *what)
{
    char name[120];
    bool actual;

    fake_tick_set(ms);
    actual = debounce_update(db, raw);
    snprintf(name, sizeof(name), "t=%u raw=%d -> stable (%s)", (unsigned int)ms, (int)raw, what);
    if (expected) {
        check_true(name, actual);
    } else {
        check_false(name, actual);
    }
}

static void test_debounce_clean_press(void)
{
    debounce_t db;

    check_section("debounce: clean press and release");
    fake_tick_set(1000);
    debounce_init(&db, false);

    expect_debounce(&db, 1000, true, false, "edge just seen");
    expect_debounce(&db, 1010, true, false, "held 10 ms");
    expect_debounce(&db, 1019, true, false, "held 19 ms");
    expect_debounce(&db, 1020, true, true, "held 20 ms: accepted");
    expect_debounce(&db, 1500, true, true, "still pressed");
    expect_debounce(&db, 1600, false, true, "release edge just seen");
    expect_debounce(&db, 1619, false, true, "released 19 ms");
    expect_debounce(&db, 1620, false, false, "released 20 ms: accepted");
}

static void test_debounce_bounce(void)
{
    debounce_t db;

    check_section("debounce: bouncing contacts restart the 20 ms wait");
    fake_tick_set(0);
    debounce_init(&db, false);

    expect_debounce(&db, 100, true, false, "first contact");
    expect_debounce(&db, 103, false, false, "bounce open");
    expect_debounce(&db, 105, true, false, "contact again: wait restarts at 105");
    expect_debounce(&db, 121, true, false, "21 ms after the FIRST contact, only 16 after the last");
    expect_debounce(&db, 124, true, false, "19 ms after 105");
    expect_debounce(&db, 125, true, true, "20 ms after 105: accepted");
}

static void test_debounce_glitch(void)
{
    debounce_t db;

    check_section("debounce: a short glitch never reaches 'stable'");
    fake_tick_set(0);
    debounce_init(&db, false);

    expect_debounce(&db, 50, true, false, "glitch starts");
    expect_debounce(&db, 60, false, false, "glitch over after 10 ms");
    expect_debounce(&db, 200, false, false, "long after: still released");
}

static void test_debounce_wrap(void)
{
    debounce_t db;

    check_section("debounce across the wrap");
    fake_tick_set(0xFFFFFFF0u);
    debounce_init(&db, false);

    expect_debounce(&db, 0xFFFFFFF8u, true, false, "press 8 ms before the wrap");
    expect_debounce(&db, 0x00000002u, true, false, "10 ms held, across the wrap");
    expect_debounce(&db, 0x0000000Cu, true, true, "20 ms held: accepted");
}

int main(void)
{
    printf("Kata 06 - tick timers\n");
    test_every_basic();
    test_every_no_drift();
    test_every_wrap();
    test_debounce_clean_press();
    test_debounce_bounce();
    test_debounce_glitch();
    test_debounce_wrap();
    return check_summary();
}
