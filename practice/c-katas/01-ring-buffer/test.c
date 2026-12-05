/*
 * Tests for kata 01 - ring buffer. Do not edit; fix exercise.c instead.
 */
#include <stdio.h>

#include "check.h"
#include "ring_buffer.h"

static void test_empty(void)
{
    ring_buffer_t rb;
    uint8_t out = 0xAA;
    bool ok;

    check_section("empty buffer");
    rb_init(&rb);

    check_int("rb_count after rb_init", 0, (long)rb_count(&rb));

    ok = rb_get(&rb, &out);
    check_false("rb_get on empty buffer returns false", ok);
    check_u8("rb_get on empty buffer leaves *out alone", 0xAA, out);
}

static void test_one_byte(void)
{
    ring_buffer_t rb;
    uint8_t out = 0;
    bool ok;

    check_section("one byte in, one byte out");
    rb_init(&rb);

    ok = rb_put(&rb, 0x42);
    check_true("rb_put 0x42 returns true", ok);
    check_int("rb_count after one put", 1, (long)rb_count(&rb));

    ok = rb_get(&rb, &out);
    check_true("rb_get returns true", ok);
    check_u8("rb_get gives back 0x42", 0x42, out);
    check_int("rb_count after the get", 0, (long)rb_count(&rb));

    ok = rb_get(&rb, &out);
    check_false("second rb_get returns false (buffer empty again)", ok);
}

static void test_full(void)
{
    ring_buffer_t rb;
    uint8_t out = 0;
    bool ok;
    size_t i;
    char name[80];

    check_section("fill to capacity (7 bytes in 8 slots)");
    rb_init(&rb);

    for (i = 0; i < RB_CAPACITY; i++) {
        uint8_t value = (uint8_t)(0x10u + i);
        ok = rb_put(&rb, value);
        snprintf(name, sizeof(name), "rb_put #%zu of %u returns true", i + 1u, RB_CAPACITY);
        check_true(name, ok);
    }
    check_int("rb_count when full", (long)RB_CAPACITY, (long)rb_count(&rb));

    ok = rb_put(&rb, 0xEE);
    check_false("rb_put on a full buffer returns false", ok);
    check_int("rb_count unchanged after the refused put", (long)RB_CAPACITY, (long)rb_count(&rb));

    for (i = 0; i < RB_CAPACITY; i++) {
        uint8_t expected = (uint8_t)(0x10u + i);
        out = 0;
        ok = rb_get(&rb, &out);
        snprintf(name, sizeof(name), "rb_get #%zu returns true", i + 1u);
        check_true(name, ok);
        snprintf(name, sizeof(name), "rb_get #%zu gives the bytes in FIFO order", i + 1u);
        check_u8(name, expected, out);
    }

    ok = rb_get(&rb, &out);
    check_false("rb_get after draining returns false (0xEE was really dropped)", ok);
}

/*
 * Push and pop one byte at a time, 20 times. head and tail go round the
 * 8 slots more than twice, so every wrap from slot 7 to slot 0 is tested.
 */
static void test_wrap(void)
{
    ring_buffer_t rb;
    uint8_t out;
    bool put_ok;
    bool get_ok;
    int round;
    int failures = 0;

    check_section("wrap-around: 20 x (put, get)");
    rb_init(&rb);

    for (round = 0; round < 20; round++) {
        uint8_t value = (uint8_t)(0x40 + round);
        out = 0x00;
        put_ok = rb_put(&rb, value);
        get_ok = rb_get(&rb, &out);

        if (!put_ok || !get_ok || out != value) {
            /* Report only the first failing round, with the details. */
            if (failures == 0) {
                char name[80];
                snprintf(name, sizeof(name), "rb_get after wrap (round %d, head/tail went %d times round)",
                         round, round / (int)RB_SIZE);
                if (!put_ok) {
                    check_true(name, put_ok);
                } else if (!get_ok) {
                    check_true(name, get_ok);
                } else {
                    check_u8(name, value, out);
                }
            }
            failures = failures + 1;
        }
    }

    if (failures == 0) {
        check_true("all 20 rounds gave back the right byte", true);
    }
    check_int("rb_count after the 20 rounds", 0, (long)rb_count(&rb));
}

/* Leave the buffer partly full across the wrap, then check count and order. */
static void test_count_across_wrap(void)
{
    ring_buffer_t rb;
    uint8_t out = 0;
    int i;
    char name[80];

    check_section("rb_count and order when head has wrapped below tail");
    rb_init(&rb);

    /* put 5, get 5: head and tail both at slot 5 */
    for (i = 0; i < 5; i++) {
        (void)rb_put(&rb, 0x00);
        (void)rb_get(&rb, &out);
    }

    /* put 6 more: slots 5,6,7,0,1,2 -> head is now 3, tail is 5 */
    for (i = 0; i < 6; i++) {
        (void)rb_put(&rb, (uint8_t)(0xA0 + i));
    }
    check_int("rb_count with head (3) < tail (5)", 6, (long)rb_count(&rb));

    for (i = 0; i < 6; i++) {
        out = 0;
        (void)rb_get(&rb, &out);
        snprintf(name, sizeof(name), "byte %d read back across the wrap", i);
        check_u8(name, (uint8_t)(0xA0 + i), out);
    }
    check_int("rb_count after reading them all", 0, (long)rb_count(&rb));
}

int main(void)
{
    printf("Kata 01 - ring buffer\n");
    test_empty();
    test_one_byte();
    test_full();
    test_wrap();
    test_count_across_wrap();
    return check_summary();
}
