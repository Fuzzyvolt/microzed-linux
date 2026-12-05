/*
 * Kata 11 - partial reads and writes. Model solution.
 */
#include <errno.h>

#include "fake_io.h"
#include "partial_io.h"

int write_all(int fd, const uint8_t *buf, size_t count)
{
    size_t done = 0;

    while (done < count) {
        size_t left = count - done;
        ssize_t sent = sys_write(fd, buf + done, left);

        if (sent < 0) {
            if (errno == EINTR) {
                continue;       /* interrupted before writing anything: retry */
            }
            return -1;          /* real error: errno says which */
        }
        done = done + (size_t)sent;
    }
    return 0;
}

ssize_t read_exact(int fd, uint8_t *buf, size_t count)
{
    size_t done = 0;

    while (done < count) {
        size_t left = count - done;
        ssize_t got = sys_read(fd, buf + done, left);

        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (got == 0) {
            break;              /* end of file: return what we have */
        }
        done = done + (size_t)got;
    }
    return (ssize_t)done;
}

ssize_t copy_fd(int in_fd, int out_fd)
{
    uint8_t chunk[COPY_CHUNK];
    size_t total = 0;

    for (;;) {
        ssize_t got = sys_read(in_fd, chunk, sizeof(chunk));
        int write_result;

        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (got == 0) {
            break;              /* end of file */
        }

        /* write_all, not one sys_write: the output may take less than 'got'. */
        write_result = write_all(out_fd, chunk, (size_t)got);
        if (write_result != 0) {
            return -1;
        }
        total = total + (size_t)got;
    }
    return (ssize_t)total;
}
