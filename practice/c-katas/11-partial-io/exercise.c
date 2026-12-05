/*
 * Kata 11 - partial reads and writes. Your code goes here.
 * Read partial_io.h (the picture and the loop) and README.md first.
 */
#include <errno.h>

#include "fake_io.h"
#include "partial_io.h"

int write_all(int fd, const uint8_t *buf, size_t count)
{
    /* TODO:
     *   size_t done = 0
     *   while done < count:
     *       sent = sys_write(fd, buf + done, count - done)
     *       if sent < 0:
     *           if errno == EINTR: continue
     *           return -1
     *       done += (size_t)sent       <- the step that's easy to forget
     *   return 0
     */
    (void)fd;
    (void)buf;
    (void)count;
    return -1;
}

ssize_t read_exact(int fd, uint8_t *buf, size_t count)
{
    /* TODO: same loop shape as write_all, plus:
     *       sys_read returned 0 -> end of file: stop and return what you have. */
    (void)fd;
    (void)buf;
    (void)count;
    return -1;
}

ssize_t copy_fd(int in_fd, int out_fd)
{
    /* TODO:
     *   uint8_t chunk[COPY_CHUNK]; total = 0
     *   loop:
     *       got = sys_read(in_fd, chunk, sizeof(chunk))     (one read; any size is fine)
     *       EINTR -> again; other error -> -1; 0 -> done: return total
     *       write_all(out_fd, chunk, got)  -- NOT a single sys_write
     *       failed -> -1
     *       total += got
     */
    (void)in_fd;
    (void)out_fd;
    return -1;
}
