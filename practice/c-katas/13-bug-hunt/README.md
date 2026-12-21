# Kata 13: bug hunt with debugging tools

**Start here:** [`visual/bug-hunt.html`](../../visual/bug-hunt.html). One page with the picture, a gdb session you can tap through, the example program explained line by line, practice questions, and hints for each tool in this kata. Open it in a browser, on the laptop or the phone.

This kata works differently from the others. `exercise.c` is finished code that loads a small settings file (`device_cfg.h` describes it). It compiles without warnings, and it has four bugs. Each test section names a tool. Use that tool to find the line, then fix it.

```
 section  symptom                                 tool
 1        "file not found", but the file is there   strace
 2        a setting changes by itself               gdb watchpoint
 3        open files pile up                       valgrind --track-fds=yes
 4        crash with a fault address               addr2line (or gdb + bt)
```

Don't read the code looking for the bugs. You would find them, but the point is to practise the tools, because on a real product the code is 50,000 lines and the bug isn't in the part you would read first.

This kata is built with `-O0`, without the sanitizers, and with fixed addresses (`-no-pie`), so that gdb and addr2line behave as they do on firmware. The Makefile explains each flag.

## Run
```bash
make
```

Do the sections in order. Section 1's bug makes every later section fail too.

## 1. strace: what the program really asked the kernel for

strace prints every system call a program makes, with its arguments and result. When a program says "file not found", strace shows which name it actually tried to open.

**laptop** (in this kata's folder, after `make`):

```bash
strace -e trace=openat ./test_exercise
```

Look for the `openat(...) = -1 ENOENT` line and compare its path with the path the test printed.

## 2. gdb watchpoint: who wrote this variable?

`gain` is set to 1200 by line 1 of the file, but ends up with another value, and no line of the file sets it again. A watchpoint stops the program on every write to a memory address, wherever in the code the write comes from.

**laptop**:

```bash
gdb ./test_exercise
```

Then type these at the `(gdb)` prompt, one by one:

```
break test_name_too_long
run
break cfg_load
continue
watch -l cfg->gain
continue
continue
bt
```

- `break test_name_too_long` then `run`: stop in section 2.
- `break cfg_load` then `continue`: stop when section 2 calls `cfg_load`. Now `cfg` exists.
- `watch -l cfg->gain`: `-l` watches the *location* (the address), so the watchpoint keeps working after `cfg` goes out of scope.
- The first `continue` stops at the legitimate write (0 → 1200). The second stops at the write that shouldn't happen.
- `bt` (backtrace) shows the chain of calls that led there, with the arguments.

Type `quit` to leave gdb.

## 3. valgrind: what is still open at exit?

The test calls `cfg_load` 10 times on a file with an unknown key, and 10 file descriptors stay open. A daemon doing this once a minute stops working after a few days ("Too many open files").

**laptop**:

```bash
valgrind --track-fds=yes ./test_exercise
```

At the end, valgrind lists every descriptor still open, with the call stack that opened it. Scroll down that stack to the first line in `exercise.c`. That is where the file was opened. Then look for the paths that leave the function without closing it.

`strace -e trace=openat,close ./test_exercise` shows the same thing: opens without a matching close.

## 4. addr2line: from a fault address to a source line

A line with a typo crashes the program. The test installs a fault handler that prints the program counter, the way a Cortex-M HardFault handler or a kernel oops does:

```
*** FAULT: signal 11 (SIGSEGV), bad address (nil)
*** pc = 0x40218e
*** find the line:  addr2line -f -e ./test_exercise 0x40218e
```

**laptop** (use the address from *your* output):

```bash
addr2line -f -e ./test_exercise 0x40218e
```

`-f` prints the function name too. The "bad address (nil)" line is a second clue: the code wrote through a NULL pointer.

gdb finds the same line: `gdb ./test_exercise`, `run`, and after the crash `bt`.

Fixing the crash in the obvious way creates a new section 3-style bug. The test checks for that too.

## Traps this kata tests
- `snprintf` into a small buffer, with its return value ignored: the path is silently cut.
- A string copy with no size: it writes over the next fields in the struct. AddressSanitizer would *not* catch this one, because the write stays inside the same struct.
- Off by one on the name length: 7 characters fit in `name[8]`, 8 don't.
- An early `return` that skips `fclose()`.
- `strchr()` returning `NULL`, used without a check.

## Check yourself
1. Why did the overflowing name corrupt `gain` and `offset` and not crash? In which order do `name`, `gain` and `offset` sit in memory? Use `print &cfg->name` and `print &cfg->gain` in gdb.
2. `addr2line` needs the exact binary that crashed, built with `-g`. Why does your release process need to keep the ELF file of every firmware version you ship?
3. With `-O2` instead of `-O0`, which of these tools still works, and what changes? Try `make CFLAGS="-Wall -g -O2 -fno-pie -no-pie -I../common"` (a `CFLAGS` on the command line replaces all the Makefile's flags, so `-I../common` has to be in it too).
4. Katas 01–12 run under AddressSanitizer, but here it would report none of bugs 2–4. Why can't it see bug 2? (Hint: the write never leaves the `device_cfg_t` struct.) And bug 3? (Hint: a file descriptor is not memory.)
5. A hardware watchpoint on a Cortex-M (the DWT unit) works the same way. How many can you set at once on a Cortex-M4? (Hint: comparators.)

## Doing the same on the board (not tested yet)

None of these tools are on the board yet. To try them there, enable them in Buildroot (`make menuconfig` in `~/br-microzed`), then `make`:
- strace: Target packages → Debugging → strace (`BR2_PACKAGE_STRACE`).
- gdbserver: Target packages → Debugging → gdb (`BR2_PACKAGE_GDB`), with "gdbserver" selected.
- Cross gdb for the laptop: Toolchain → "Build cross gdb for the host" (`BR2_PACKAGE_HOST_GDB`). It ends up as `~/br-microzed/host/bin/arm-linux-gdb`.
- valgrind: Target packages → Debugging → valgrind (`BR2_PACKAGE_VALGRIND`).

Then debug a board program from the laptop: on the board run `gdbserver :2345 ./prog`, and on the laptop run `arm-linux-gdb ./prog` with the unstripped binary, followed by `target remote 10.0.0.134:2345` at the gdb prompt.

For a kernel module, an oops prints `PC is at practice_write+0x1c/0x60 [practice]`. The kernel tree has a script that turns that into a source line:

```bash
~/br-microzed/build/linux-*/scripts/faddr2line practice.ko practice_write+0x1c/0x60
```

## References
- `man strace`, `man addr2line`, and the valgrind manual: [valgrind.org/docs/manual](https://valgrind.org/docs/manual/manual-core.html) (`--track-fds`).
- GDB manual: [Setting watchpoints](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Set-Watchpoints.html).
- Linux kernel documentation: [Bug hunting](https://docs.kernel.org/admin-guide/bug-hunting.html) (reading an oops, `faddr2line`).
- Buildroot manual, "Using gdb in Buildroot".
