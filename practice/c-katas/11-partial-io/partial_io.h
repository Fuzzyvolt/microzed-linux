/*
 * partial_io.h - read() and write() done right. Do not change this file;
 * write exercise.c.
 *
 * write(fd, buf, 10) may return 4: only 4 bytes went out. The caller must
 * send the other 6 itself:
 *
 *   buf:  [ 0 1 2 3 | 4 5 6 7 8 9 ]
 *          \_sent_/   \_still to send: buf + 4, 10 - 4 bytes_/
 *
 *   loop: sent = write(fd, buf + done, count - done)
 *         -1 and errno == EINTR  -> nothing happened, try again
 *         -1 otherwise           -> real error, give up (errno tells why)
 *         else                   -> done += sent
 *
 * read() works the same way, plus: 0 means end of file (the other side
 * closed, or the file is finished). Looping on 0 waiting for more bytes
 * never ends.
 *
 * These three functions use sys_read() / sys_write() from fake_io.h
 * (the real ones would be read() / write()). Ignore EAGAIN: these are
 * blocking file descriptors, so EAGAIN counts as an ordinary error here.
 */
#ifndef PARTIAL_IO_H
#define PARTIAL_IO_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define COPY_CHUNK 16u      /* buffer size for copy_fd */

/*
 * Write all 'count' bytes. Retry after partial writes and EINTR.
 * Return 0 on success; -1 on any other error (errno as set by sys_write).
 * count 0: return 0 without calling sys_write.
 */
int write_all(int fd, const uint8_t *buf, size_t count);

/*
 * Read until 'count' bytes have arrived or end of file. Retry after EINTR.
 * Return the number of bytes read (count, or fewer if EOF came first),
 * or -1 on any other error (errno as set by sys_read).
 */
ssize_t read_exact(int fd, uint8_t *buf, size_t count);

/*
 * Copy everything from in_fd to out_fd until end of file, through a
 * COPY_CHUNK-byte buffer. Return the total number of bytes copied,
 * or -1 on an error from either side.
 */
ssize_t copy_fd(int in_fd, int out_fd);

#endif /* PARTIAL_IO_H */
