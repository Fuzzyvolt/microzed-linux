/*
 * Tests for kata 11 - partial reads and writes. Do not edit; fix exercise.c instead.
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "fake_io.h"
#include "partial_io.h"

#define FD_IN  3
#define FD_OUT 4

static uint8_t g_message[50];

static void make_message(void)
{
    size_t i;

    for (i = 0; i < sizeof(g_message); i++) {
        g_message[i] = (uint8_t)('A' + (i % 26u));
    }
}

static void check_written(const char *what, const uint8_t *expected, size_t len)
{
    char name[140];

    snprintf(name, sizeof(name), "%s: bytes written", what);
    check_int(name, (long)len, (long)fake_written_len());
    if (fake_written_len() == len) {
        snprintf(name, sizeof(name), "%s: data written, in order", what);
        check_bytes(name, expected, fake_written_data(), len);
    }
}

static void test_write_all(void)
{
    int result;

    check_section("write_all");

    fake_io_reset();
    result = write_all(FD_OUT, g_message, 10);
    check_int("10 bytes, output takes everything: returns 0", 0, result);
    check_int("10 bytes, output takes everything: 1 call", 1, fake_write_call_count());
    check_written("10 bytes in one go", g_message, 10);

    fake_io_reset();
    fake_write_max_chunk(3);
    result = write_all(FD_OUT, g_message, 10);
    check_int("10 bytes, output takes 3 at a time: returns 0", 0, result);
    check_int("10 bytes, 3 at a time: 4 calls (3+3+3+1)", 4, fake_write_call_count());
    check_written("3 at a time", g_message, 10);

    fake_io_reset();
    fake_write_max_chunk(3);
    fake_fail_write_call(2, EINTR);
    result = write_all(FD_OUT, g_message, 10);
    check_int("EINTR on call 2: retried, returns 0", 0, result);
    check_written("EINTR on call 2", g_message, 10);

    fake_io_reset();
    fake_write_max_chunk(3);
    fake_fail_write_call(2, EIO);
    result = write_all(FD_OUT, g_message, 10);
    check_int("EIO on call 2: returns -1", -1, result);
    check_int("EIO on call 2: errno is EIO", EIO, errno);
    check_int("EIO on call 2: gave up (no 3rd call)", 2, fake_write_call_count());

    fake_io_reset();
    result = write_all(FD_OUT, g_message, 0);
    check_int("count 0: returns 0", 0, result);
    check_int("count 0: no sys_write call", 0, fake_write_call_count());
}

static void test_read_exact(void)
{
    uint8_t buf[60];
    ssize_t got;

    check_section("read_exact");

    fake_io_reset();
    fake_read_source(g_message, 10, 3);
    memset(buf, 0, sizeof(buf));
    got = read_exact(FD_IN, buf, 10);
    check_int("10 bytes arriving 3 at a time: returns 10", 10, (long)got);
    check_bytes("10 bytes arriving 3 at a time: data", g_message, buf, 10);

    fake_io_reset();
    fake_read_source(g_message, 50, 4);
    memset(buf, 0, sizeof(buf));
    got = read_exact(FD_IN, buf, 6);
    check_int("ask 6 of 50 available: returns 6", 6, (long)got);
    check_bytes("ask 6: data", g_message, buf, 6);
    check_u8("ask 6: nothing stored past buf[5]", 0x00, buf[6]);

    fake_io_reset();
    fake_read_source(g_message, 5, 100);
    got = read_exact(FD_IN, buf, 10);
    check_int("ask 10, only 5 before EOF: returns 5", 5, (long)got);

    fake_io_reset();
    fake_read_source(g_message, 0, 100);
    got = read_exact(FD_IN, buf, 10);
    check_int("empty input: returns 0", 0, (long)got);

    fake_io_reset();
    fake_read_source(g_message, 10, 4);
    fake_fail_read_call(1, EINTR);
    memset(buf, 0, sizeof(buf));
    got = read_exact(FD_IN, buf, 10);
    check_int("EINTR on the first call: retried, returns 10", 10, (long)got);
    check_bytes("EINTR on the first call: data", g_message, buf, 10);

    fake_io_reset();
    fake_read_source(g_message, 10, 4);
    fake_fail_read_call(2, EIO);
    got = read_exact(FD_IN, buf, 10);
    check_int("EIO on call 2: returns -1", -1, (long)got);
    check_int("EIO on call 2: errno is EIO", EIO, errno);
}

static void test_copy_fd(void)
{
    ssize_t copied;

    check_section("copy_fd");

    fake_io_reset();
    fake_read_source(g_message, 50, 7);
    fake_write_max_chunk(5);
    copied = copy_fd(FD_IN, FD_OUT);
    check_int("50 bytes, reads of 7, writes of 5: returns 50", 50, (long)copied);
    check_written("copy 50 bytes", g_message, 50);

    fake_io_reset();
    fake_read_source(g_message, 0, 7);
    copied = copy_fd(FD_IN, FD_OUT);
    check_int("empty input: returns 0", 0, (long)copied);
    check_int("empty input: no sys_write call", 0, fake_write_call_count());

    fake_io_reset();
    fake_read_source(g_message, 50, 16);
    fake_fail_read_call(2, EINTR);
    copied = copy_fd(FD_IN, FD_OUT);
    check_int("EINTR while reading: returns 50", 50, (long)copied);
    check_written("EINTR while reading", g_message, 50);

    fake_io_reset();
    fake_read_source(g_message, 50, 16);
    fake_fail_read_call(2, EIO);
    copied = copy_fd(FD_IN, FD_OUT);
    check_int("EIO while reading: returns -1", -1, (long)copied);
    check_int("EIO while reading: errno is EIO", EIO, errno);

    fake_io_reset();
    fake_read_source(g_message, 50, 16);
    fake_write_max_chunk(5);
    fake_fail_write_call(3, EPIPE);
    copied = copy_fd(FD_IN, FD_OUT);
    check_int("EPIPE while writing: returns -1", -1, (long)copied);
    check_int("EPIPE while writing: errno is EPIPE", EPIPE, errno);
}

int main(void)
{
    printf("Kata 11 - partial reads and writes\n");
    make_message();
    test_write_all();
    test_read_exact();
    test_copy_fd();
    return check_summary();
}
