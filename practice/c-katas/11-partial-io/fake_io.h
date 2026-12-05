/*
 * fake_io.h - stand-ins for the POSIX read() and write() system calls, so the
 * test can make them misbehave on purpose. Given: do not change.
 *
 * sys_read / sys_write behave like read(2) / write(2):
 *   - they may transfer FEWER bytes than asked (a pipe, a socket, a serial
 *     port, a signal arriving...) and return how many they did
 *   - sys_read returns 0 at end of file
 *   - on an error they return -1 and set errno (EINTR = "a signal interrupted
 *     me before I did anything, just call me again")
 *
 * In real code you would call read() and write() from <unistd.h>; the names
 * are different here only so the fakes cannot clash with the real ones.
 * The fd argument is ignored: there is one fake input and one fake output.
 */
#ifndef FAKE_IO_H
#define FAKE_IO_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>      /* ssize_t */

ssize_t sys_read(int fd, void *buf, size_t count);
ssize_t sys_write(int fd, const void *buf, size_t count);

/* ---- test controls (only test.c calls these) ---- */

/* Forget everything: no input, unlimited write chunk, no planned errors. */
void fake_io_reset(void);

/* sys_read will deliver 'data', at most max_chunk bytes per call, then EOF. */
void fake_read_source(const uint8_t *data, size_t len, size_t max_chunk);

/* sys_write will accept at most max_chunk bytes per call. */
void fake_write_max_chunk(size_t max_chunk);

/* Make call number 'call_number' (1 = first call) fail with errno = err. */
void fake_fail_read_call(int call_number, int err);
void fake_fail_write_call(int call_number, int err);

/* What was written so far, and how many calls were made. */
const uint8_t *fake_written_data(void);
size_t fake_written_len(void);
int fake_read_call_count(void);
int fake_write_call_count(void);

#endif /* FAKE_IO_H */
