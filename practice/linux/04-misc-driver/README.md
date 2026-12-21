# 04: Misc character driver /dev/practice

**Start here:** [`visual/char-driver.html`](../../visual/char-driver.html). One page with the picture, the example driver explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

An out-of-tree kernel module that creates `/dev/practice`, a 64-byte buffer you can write to and read from with `echo`, `cat` and `dd`.

What was tested: the starter, the model solution and the example were built for 32-bit ARM against Linux 6.12.70, and run in QEMU (emulated ARM board, 2 CPUs). The solution and the example build without warnings. The starter gives "defined but not used" warnings until you fill in the TODOs. With the solution, all 8 steps of `test.sh` gave the output below. **Not tested:** the build with Buildroot's compiler and kernel tree, and anything on the real board.

## Concept

What happens on `echo hi > /dev/practice`:

```
 shell (user space)
   fd = open("/dev/practice", O_WRONLY)
   write(fd, "hi\n", 3)
      |  system call
      v
 VFS: looks at the open file, finds its file_operations
      |  /dev/practice is char device major 10 (misc), minor N:
      |  the misc core found our struct miscdevice at open() time
      v
 practice_write(file, ubuf = user pointer to "hi\n", count = 3, ppos = &file->f_pos)
      |  copy_from_user(practice_buf + *ppos, ubuf, 3)
      v
 practice_buf[64] = "hi\n...", practice_len = 3, *ppos = 3, return 3
```

`ubuf` is a user-space address. The kernel must not dereference it directly (it may be invalid or paged out). `copy_to_user()` and `copy_from_user()` do the checked copy. They return the number of bytes they **could not** copy: 0 means success.

`*ppos` is the file position, one per open file. `cat` reads until `read()` returns 0:

```
 cat:  read(fd, buf, 4096) -> 22 bytes      driver moves *ppos 0 -> 22
       read(fd, buf, 4096) -> 0             *ppos 22 = end of data -> cat stops

 driver that forgets *ppos:
       read(fd, buf, 4096) -> 22 bytes      *ppos stays 0
       read(fd, buf, 4096) -> 22 bytes      same bytes again, forever
```

The rules your driver follows:
- **read**: from `*ppos`, at most `count` bytes, at most what is stored. Return the number of bytes copied; return 0 at the end. Move `*ppos`.
- **write**: store at `*ppos`. This driver refuses a write that does not fit (`-ENOSPC`) instead of storing part of it. Return `count` (all taken). Move `*ppos`.
- **lock**: two processes can call read/write at the same time (two CPUs). A mutex protects the buffer and the length. A mutex (not a spinlock) because `copy_*_user` may sleep.

Why "misc": a misc device is a normal character device with major 10. `misc_register()` picks a free minor and creates `/dev/<name>` for you. That removes the `alloc_chrdev_region` + `cdev_add` + `class_create` + `device_create` steps your myled driver did by hand.

## What to write

In `practice.c`, the bodies of `practice_read()` and `practice_write()`. Registration and the file_operations table are given.

Model solution: `solution/practice.c` (with its own `solution/Makefile`).

Stuck? The page has a hint for each function, then the steps: "Your turn", then "Write it".

## Build and run

**laptop**:

```bash
cd ~/microzed-linux/practice/linux/04-misc-driver && make push
```

**board**:

```bash
sh /root/ex04/test.sh
```

By hand, one step at a time (board, after `insmod /root/ex04/practice.ko`):

**board**:

```bash
echo "hello practice driver" > /dev/practice; cat /dev/practice
```

**board**:

```bash
dd if=/dev/practice bs=4 count=20
```

**board**:

```bash
rmmod practice
```

The solution, to compare behaviour:

**laptop**:

```bash
make push-solution
```

**board** (copies over the same file name, so `test.sh` loads the solution now):

```bash
sh /root/ex04/test.sh
```

### Optional: build and load it on the Mint laptop

The driver uses no board hardware, so it also runs on the laptop's own kernel. This needs the headers for the running kernel (`/lib/modules/$(uname -r)/build`; on Mint that is the `linux-headers-$(uname -r)` package, an install, your decision).

**laptop** (check Secure Boot first):

```bash
mokutil --sb-state
```

If it says "SecureBoot enabled", the Mint kernel refuses unsigned modules: `insmod` fails with "Key was rejected by service" (or a lockdown message in `dmesg`). Then either sign the module with a key you enrolled in MOK, or use the board. Do not turn Secure Boot off just for this exercise.

**laptop**:

```bash
make native && sudo insmod practice.ko && echo hi | sudo tee /dev/practice && sudo cat /dev/practice
```

**laptop** (on Mint, `dmesg` needs sudo):

```bash
sudo dmesg | tail -n 5; sudo rmmod practice
```

Mint's kernel may be older than 6.11; this driver has no `.remove` callback, so it builds the same on both.

## Expected output

From `test.sh` with the solution (timestamps, the minor number and BusyBox's exact dd wording will differ):

```
=== 1. load the module
crw-------    1 root     root       10, 123 Jan  1 00:20 /dev/practice

=== 2. write with echo, read back with cat
hello practice driver

=== 3. read 4 bytes per read() with dd (tests *ppos; count=20 stops a driver that never returns 0)
hello practice driver
5+1 records in
5+1 records out

=== 4. write exactly 64 bytes in one write() (fits)
1+0 records in
1+0 records out
bytes stored: 64

=== 5. write 100 bytes in one write() (too big: expect 'No space left on device')
dd: ... No space left on device
1+0 records in
0+0 records out
dd exit status: 1 (not 0 = refused)
bytes stored: 64 (unchanged: a refused write stores nothing)

=== 6. seven 10-byte writes on one open file (the 7th does not fit)
dd: ... No space left on device
7+0 records in
6+0 records out
bytes stored: 60

=== 7. kernel messages
[  1201.330000] practice: write of 100 bytes at 0 refused: 64 bytes free
[  1201.340000] practice: wrote 10 bytes at 0, 10 bytes stored
[  1201.340000] practice: wrote 10 bytes at 10, 20 bytes stored
[  1201.340000] practice: wrote 10 bytes at 20, 30 bytes stored
[  1201.340000] practice: wrote 10 bytes at 30, 40 bytes stored
[  1201.340000] practice: wrote 10 bytes at 40, 50 bytes stored
[  1201.340000] practice: wrote 10 bytes at 50, 60 bytes stored
[  1201.340000] practice: write of 10 bytes at 60 refused: 4 bytes free

=== 8. unload
/dev/practice is gone
```

Notes on the numbers:
- Step 3: 22 bytes ("hello practice driver" + newline) in 4-byte reads = 5 full reads + 1 short read (2 bytes), then a read that returns 0. "5+1" means 5 full blocks and 1 partial block.
- Step 6: one `dd` keeps the file open, so `*ppos` moves 0, 10, 20 ... 60. The 7th write at position 60 has only 4 bytes of room and is refused.
- dd lines may also include a "bytes copied" line, depending on the BusyBox build.

With the **starter** (nothing filled in), step 2 prints a shell write error ending in "Invalid argument" and `cat` prints nothing.

## Check yourself

1. Remove the `*ppos = ...` line from read. What does step 3 print now, and why does `count=20` matter?
2. Make write return 0 instead of `count`. What does `echo hi > /dev/practice` do? (The shell retries a write that took 0 bytes.)
3. In read, compute `practice_len - *ppos` *before* checking `*ppos >= practice_len`, with both as `size_t`. What value do you get when `*ppos` is 22 and `practice_len` is 10 (after a shorter write from another process)? What would `copy_to_user` then try to do?
4. Open `/dev/practice` in two shells: `exec 3<>/dev/practice` in each, then `echo abc >&3` in one and `cat <&3` in the other. What does the second shell read, and why? (One buffer, but one `*ppos` per open file.)
5. Change the size check to "truncate": store only what fits and return that smaller number. Run step 5 again. What does `dd` report now, and how many `write()` calls does it make?
6. Remove the mutex and think of two writers on two CPUs at the same time. Which two lines can interleave so that `practice_len` does not match the data?

## Common mistakes

- **Forgetting to store the new position in `*ppos`.** `cat` never sees end of file and prints the data forever.
- **Returning 0 from write.** 0 means "I took nothing"; the caller retries forever. Return `count` (or the bytes you took).
- **Treating `copy_to_user` like a function that returns `-EFAULT`.** It returns the number of bytes not copied (an `unsigned long`). Test `!= 0` and then return `-EFAULT` yourself. Returning its result directly gives user space a positive "byte count" that is wrong.
- **`size_t` underflow.** `size_t` has no negative numbers: `10 - 22` is about 4 billion, and the "smaller of count and available" check then lets a huge copy through. Check the order first, subtract second.
- **Calling `write()` inside write.** The driver's write is already the end of the chain; calling `write()`/`vfs_write()` on the same file from there recurses into itself (and deadlocks on the mutex). Copy into your buffer, that is all.
- **Forgetting to unlock on an error path.** The next `cat` then hangs forever in `mutex_lock_interruptible` (Ctrl-C gets you out, thanks to "interruptible"). The solution has one `out_unlock:` label for every way out.
- **Service vs driver.** There is no process behind `/dev/practice`. When nobody calls read or write, no code of yours runs. Stop it with `rmmod`, not `kill`.
- **Looking for driver messages with `journalctl` or in `/var/log/messages`.** `pr_info()` goes to the kernel ring buffer: `dmesg`. (klogd may also copy them to `/var/log/messages`, but `dmesg` is the source.)

## Version notes

- `struct miscdevice`, `misc_register()` (returns int) and `misc_deregister()` (returns void) are unchanged in 6.12. `MISC_DYNAMIC_MINOR` is 255; the kernel then picks the real minor.
- `module_misc_device()` would replace `practice_init`/`practice_exit` in one line; the explicit form shows what happens and logs it.

## Sources

- `include/linux/miscdevice.h` (6.12): https://elixir.bootlin.com/linux/v6.12/source/include/linux/miscdevice.h
- `copy_to_user`/`copy_from_user`: https://elixir.bootlin.com/linux/v6.12/source/include/linux/uaccess.h and the kernel API docs, https://docs.kernel.org/core-api/kernel-api.html
- Locking (mutex vs spinlock): https://docs.kernel.org/kernel-hacking/locking.html
- Building external modules: https://docs.kernel.org/kbuild/modules.html
- Bootlin "Linux kernel and driver development" (character drivers, `file_operations`, misc subsystem): https://bootlin.com/training/kernel/
