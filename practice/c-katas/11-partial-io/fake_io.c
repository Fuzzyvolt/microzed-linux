/*
 * fake_io.c - fake read()/write() for kata 11. Given: do not change.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fake_io.h"

#define SINK_SIZE   512u
#define MAX_CALLS   1000        /* more calls than this = an endless loop */

static const uint8_t *g_source = NULL;
static size_t g_source_len = 0;
static size_t g_source_pos = 0;
static size_t g_read_max_chunk = 0;

static uint8_t g_sink[SINK_SIZE];
static size_t g_sink_len = 0;
static size_t g_write_max_chunk = SINK_SIZE;

static int g_read_calls = 0;
static int g_write_calls = 0;
static int g_read_fail_call = 0;
static int g_read_fail_errno = 0;
static int g_write_fail_call = 0;
static int g_write_fail_errno = 0;

static size_t smaller(size_t a, size_t b)
{
    if (a < b) {
        return a;
    }
    return b;
}

/* Stop the test with a clear message instead of hanging forever. */
static void stop_if_endless(int calls, const char *name)
{
    if (calls > MAX_CALLS) {
        printf("\n  FAIL  more than %d calls to %s: an endless loop "
               "(not advancing, not stopping at EOF, or retrying an error forever?)\n",
               MAX_CALLS, name);
        exit(1);
    }
}

ssize_t sys_read(int fd, void *buf, size_t count)
{
    size_t remaining;
    size_t n;

    (void)fd;
    g_read_calls = g_read_calls + 1;
    stop_if_endless(g_read_calls, "sys_read");

    if (g_read_calls == g_read_fail_call) {
        errno = g_read_fail_errno;
        return -1;
    }

    remaining = g_source_len - g_source_pos;
    n = smaller(count, smaller(remaining, g_read_max_chunk));
    if (n > 0u) {
        memcpy(buf, g_source + g_source_pos, n);
        g_source_pos = g_source_pos + n;
    }
    return (ssize_t)n;      /* 0 when the source is used up: EOF */
}

ssize_t sys_write(int fd, const void *buf, size_t count)
{
    size_t n;

    (void)fd;
    g_write_calls = g_write_calls + 1;
    stop_if_endless(g_write_calls, "sys_write");

    if (g_write_calls == g_write_fail_call) {
        errno = g_write_fail_errno;
        return -1;
    }

    n = smaller(count, g_write_max_chunk);
    if (g_sink_len + n > SINK_SIZE) {
        errno = ENOSPC;
        return -1;
    }
    if (n > 0u) {
        memcpy(&g_sink[g_sink_len], buf, n);
        g_sink_len = g_sink_len + n;
    }
    return (ssize_t)n;
}

void fake_io_reset(void)
{
    g_source = NULL;
    g_source_len = 0;
    g_source_pos = 0;
    g_read_max_chunk = 0;
    g_sink_len = 0;
    g_write_max_chunk = SINK_SIZE;
    g_read_calls = 0;
    g_write_calls = 0;
    g_read_fail_call = 0;
    g_read_fail_errno = 0;
    g_write_fail_call = 0;
    g_write_fail_errno = 0;
    errno = 0;
}

void fake_read_source(const uint8_t *data, size_t len, size_t max_chunk)
{
    g_source = data;
    g_source_len = len;
    g_source_pos = 0;
    g_read_max_chunk = max_chunk;
}

void fake_write_max_chunk(size_t max_chunk)
{
    g_write_max_chunk = max_chunk;
}

void fake_fail_read_call(int call_number, int err)
{
    g_read_fail_call = call_number;
    g_read_fail_errno = err;
}

void fake_fail_write_call(int call_number, int err)
{
    g_write_fail_call = call_number;
    g_write_fail_errno = err;
}

const uint8_t *fake_written_data(void)
{
    return g_sink;
}

size_t fake_written_len(void)
{
    return g_sink_len;
}

int fake_read_call_count(void)
{
    return g_read_calls;
}

int fake_write_call_count(void)
{
    return g_write_calls;
}
