/*
 * Tests for kata 00 - C warm-up. Do not edit; fix exercise.c instead.
 */
#define _XOPEN_SOURCE 700
#include <signal.h>
#include <stdio.h>
#include <sys/time.h>
#include <unistd.h>

#include "check.h"
#include "warm_up.h"

static void test_swap(void)
{
    int a = 5;
    int b = 9;

    check_section("swap");
    swap(&a, &b);
    check_int("a was 5 and b was 9: a is now", 9, a);
    check_int("a was 5 and b was 9: b is now", 5, b);
}

static void check_thermo(const char *when, const thermo_t *t, int now, int low, int high)
{
    char name[80];

    snprintf(name, sizeof name, "%s: now", when);
    check_int(name, now, t->now);
    snprintf(name, sizeof name, "%s: low", when);
    check_int(name, low, t->low);
    snprintf(name, sizeof name, "%s: high", when);
    check_int(name, high, t->high);
}

static void test_thermo(void)
{
    thermo_t t = { 1000, 1000, 1000 };
    thermo_t cold = { 1000, 1000, 1000 };

    check_section("thermo_init");
    thermo_init(&t, 21);
    check_thermo("start with 21", &t, 21, 21, 21);
    thermo_init(&cold, -8);
    check_thermo("start with -8", &cold, -8, -8, -8);
    check_int("the first thermometer still says", 21, t.now);

    check_section("thermo_add");
    thermo_init(&t, 21);
    if (t.now != 21 || t.low != 21 || t.high != 21) {
        t.now = 21;     /* so these checks work before thermo_init does */
        t.low = 21;
        t.high = 21;
    }
    thermo_add(&t, 25);
    check_thermo("then 25", &t, 25, 21, 25);
    thermo_add(&t, 23);
    check_thermo("then 23", &t, 23, 21, 25);
    thermo_add(&t, -4);
    check_thermo("then -4", &t, -4, -4, 25);
}

static void test_find(void)
{
    /* The last byte is not part of the 5 bytes that find_byte may look at. */
    const uint8_t data[6] = { 0x10, 0x7E, 0x33, 0x7E, 0x00, 0x99 };
    int where = -1;
    bool found;

    check_section("find_byte in 10 7E 33 7E 00");
    found = find_byte(data, 5, 0x33, &where);
    check_true("33 is found", found);
    check_int("33 is at position", 2, where);

    where = -1;
    found = find_byte(data, 5, 0x10, &where);
    check_true("10 is found", found);
    check_int("10 is at position", 0, where);

    where = -1;
    found = find_byte(data, 5, 0x00, &where);
    check_true("00 is found", found);
    check_int("00 is at position", 4, where);

    where = -1;
    (void)find_byte(data, 5, 0x7E, &where);
    check_int("7E is there twice: the first one is at", 1, where);

    where = -1;
    found = find_byte(data, 5, 0x99, &where);
    check_false("99 comes after the 5 bytes, so it is not found", found);
    check_int("not found: *where is left alone", -1, where);

    where = -1;
    found = find_byte(data, 0, 0x10, &where);
    check_false("nothing is found in 0 bytes", found);
}

/* A signal plays the interrupt: Linux runs this function in the middle of
 * whatever the program is doing. */
static volatile bool g_ready;

static void on_alarm(int sig)
{
    (void)sig;
    g_ready = true;
}

/* Runs if wait_ready never comes back. Without it, the test would just hang. */
static void on_stuck(int sig)
{
    static const char text[] =
        "  FAIL  wait_ready is still waiting: it must stop after \"looks\" looks\n";

    (void)sig;
    if (write(STDOUT_FILENO, text, sizeof text - 1) < 0) {
        _exit(2);
    }
    _exit(1);
}

static void test_wait(void)
{
    struct itimerval in_20_ms = { { 0, 0 }, { 0, 20000 } };

    check_section("wait_ready");
    g_ready = true;
    check_true("ready before the first look", wait_ready(&g_ready, 1));

    fflush(stdout);
    signal(SIGALRM, on_stuck);
    alarm(2);
    g_ready = false;
    check_false("never ready: give up after 1000 looks", wait_ready(&g_ready, 1000));

    g_ready = true;
    check_false("0 looks: it may not look at all", wait_ready(&g_ready, 0));

    alarm(0);
    g_ready = false;
    signal(SIGALRM, on_alarm);
    setitimer(ITIMER_REAL, &in_20_ms, NULL);
    check_true("an interrupt sets it after 20 ms", wait_ready(&g_ready, UINT32_MAX));
}

int main(void)
{
    printf("Kata 00: C warm-up\n");
    test_swap();
    test_thermo();
    test_find();
    test_wait();
    return check_summary();
}
