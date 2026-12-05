# Kata 11: partial reads and writes (Linux user space)

On Linux, `read()` and `write()` promise less than they seem to:

```
write(fd, buf, 100)  ->  100   all of it         (usual for a disk file)
                     ->   37   only 37 bytes!    (pipe, socket, serial port, after a signal)
                     ->   -1   errno = EINTR     (a signal arrived first: nothing written, call again)
                     ->   -1   errno = EPIPE/EIO (a real error)
read(fd, buf, 100)   ->    0   end of file       (never "try again")
```

A G2-style daemon that talks to a serial port or a socket, or writes an update image to a flash partition, needs these loops. Without them, the bugs show up only under load or on another kernel. This is the user-space side of a driver's `read()` returning a count: here you are the caller who has to handle that count.

`fake_io.c` replaces `read`/`write` with `sys_read`/`sys_write`, which the test controls. They can deliver 3 bytes at a time, fail call #2 with `EINTR`, and so on. A loop that never ends is stopped after 1000 calls with a message.

## What to write
In `exercise.c`: `write_all`, `read_exact` and `copy_fd`. The loop is sketched in `partial_io.h`.

## Run
```bash
make
```

## Traps this kata tests
- Not moving the buffer pointer after a partial write, so the first bytes are sent again.
- Asking for `count` again instead of `count - done`, which overflows the caller's buffer.
- Treating `EINTR` as an error, or retrying every error forever.
- Waiting for more bytes after `read()` returned 0.
- `copy_fd` using one `write()` per chunk instead of `write_all`.

## Check yourself
1. Why does `EINTR` exist at all? What does `SA_RESTART` in `sigaction()` change?
2. A non-blocking socket returns `EAGAIN`. What should `write_all` do then? (Hint: `poll()` for `POLLOUT`.)
3. Your kernel driver's `write()` in the practice kit returns `count`. What happens to a user program that calls it with `write_all` if the driver mistakenly returns 0?
4. Why is `ssize_t` signed while `size_t` is not?

Reference: the `read(2)` and `write(2)` man pages (man7.org), the sections "RETURN VALUE" and "ERRORS".
