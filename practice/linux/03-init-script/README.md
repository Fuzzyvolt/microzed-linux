# 03: Init script and respawn

**Start here:** [`visual/boot.html`](../../visual/boot.html). One page with the picture, an example script explained line by line, practice questions, and hints for writing it yourself. You need no shell knowledge. Open it in a browser, on the laptop or the phone.

Run a small daemon two ways and see the difference:
1. An init script `/etc/init.d/S92practice` (start, stop, restart, status, pid file).
2. An `/etc/inittab` `respawn` line, where init itself restarts the daemon when it dies.

The daemon is `templogd`, a shell script that runs exercise 01's `xadc_read` every 10 s and logs the result with `logger`.

What was tested: the solution and the example ran on an emulated Zynq board (QEMU, Linux 6.8) with BusyBox 1.37.0 as the first process, built with the settings and patches of Buildroot 2026.02.x and its own `inittab`, `rcS`, `rcK`, `S01syslogd` and `S02klogd`. Start at boot, status, restart, stop, a crash, a stale pid file, respawn, removing the respawn line, and the log all behaved as described below. **Not tested:** the real board, with its own list of scripts.

## Concept

What happens at boot with BusyBox init:

```
 kernel starts /sbin/init (BusyBox, PID 1)
   |
   reads /etc/inittab, top to bottom
   |
   |- ::sysinit:/etc/init.d/rcS   runs once, init waits for it
   |      rcS runs every /etc/init.d/S??* with "start", in name order:
   |      S01syslogd, S02klogd, ... S30myled, S40pl, S90httpd,
   |      S92practice (yours), S95adcserve
   |
   |- ::respawn:/usr/bin/templogd   (if you add it)
   |      init starts it after sysinit, waits for it to exit,
   |      and starts it again, about one second later, every time
   |
   '- ::shutdown:/etc/init.d/rcK   at reboot/poweroff: S??* with "stop", reverse order
```

The two ways, side by side:

| | init script (S92practice) | inittab respawn |
|---|---|---|
| Who starts it | `rcS`, once at boot (or you, by hand) | init (PID 1) |
| If it crashes | it stays dead until someone runs `start` | init starts it again |
| Stop it by hand | `S92practice stop` | edit inittab + `kill -HUP 1` (a plain `kill` only restarts it) |
| Needs a pid file | yes, to find the process later | no, init is its parent and knows the pid |
| The daemon must | stay in the foreground (start-stop-daemon `-b` backgrounds it) | stay in the foreground (if it forks and exits, init thinks it died and starts another) |

Where the log lines go:

```
 templogd --logger--> /dev/log --> syslogd --> /var/log/messages
 kernel printk ------------------> ring buffer --> dmesg
                                       '--> klogd --> syslogd (copy)
```

On your board (from Buildroot's defaults, to confirm): `S01syslogd` and `S02klogd` exist because the default BusyBox config has `CONFIG_SYSLOGD=y` and `CONFIG_KLOGD=y`. `logread` is **not** in Buildroot's default BusyBox config (`CONFIG_LOGREAD` and the shared-memory log buffer are off) and your fragment does not add it. Read `/var/log/messages` with `tail` instead. There is no `journalctl` (that is systemd).

## What to write

1. `templogd`: the loop that runs `xadc_read` and pipes it into `logger -t templogd`, plus a `trap` for SIGTERM.
2. `S92practice`: `is_running`, `start`, `stop`, `status`. The case statement at the bottom is given.

The number 92 sits between `S90httpd` and `S95adcserve` and does not collide with your scripts (S30, S40, S90, S95) or Buildroot's low numbers.

Model solutions: `solution/templogd`, `solution/S92practice`. `inittab.snippet` is the respawn line.

## Build and run

Check what the board has first.

**board**:

```bash
ls /etc/init.d/ && ls -l /var/log/ && which logread start-stop-daemon logger
```

You should see `S01syslogd`, `/var/log/messages`, and paths for `start-stop-daemon` and `logger` (no path for `logread`).

### Part 1: the init script

**laptop** (copies `xadc_read`, `templogd`, `S92practice` and makes them executable; nothing starts):

```bash
cd ~/microzed-linux/practice/linux/03-init-script && make push
```

**board**:

```bash
/etc/init.d/S92practice start
```

**board**:

```bash
/etc/init.d/S92practice status
```

**board** (wait 20 s, then):

```bash
tail -n 8 /var/log/messages
```

**board** (the daemon is a shell script, so `pidof templogd` finds nothing; use the pid file or `ps`):

```bash
cat /var/run/templogd.pid; ps | grep [t]emplogd
```

**board** (simulate a crash: kill it hard, then ask for the status):

```bash
kill -9 $(cat /var/run/templogd.pid); /etc/init.d/S92practice status
```

It stays dead. That is the point of part 2.

**board**:

```bash
/etc/init.d/S92practice stop
```

### Part 2: respawn from inittab

Do not run both at once. Stop the init-script copy first (above).

**board** (keep a copy of the original):

```bash
cp /etc/inittab /etc/inittab.orig
```

**board** (respawn entries can go anywhere in the file; init starts them after all sysinit lines):

```bash
echo '::respawn:/usr/bin/templogd' >> /etc/inittab
```

**board** (SIGHUP tells BusyBox init to re-read inittab and start new respawn entries):

```bash
kill -HUP 1
```

**board** (note the pid):

```bash
ps | grep [t]emplogd
```

**board** (kill it; replace 412 with the pid you saw):

```bash
kill 412
```

**board** (about a second later: a new pid):

```bash
ps | grep [t]emplogd
```

**board** (you see "stopping (pid 412)" then "started (pid ...)" with the new pid):

```bash
tail -n 6 /var/log/messages
```

Undo:

**board** (Buildroot's BusyBox has `FEATURE_KILL_REMOVED=y`: init sends SIGTERM to processes whose line was removed):

```bash
cp /etc/inittab.orig /etc/inittab && kill -HUP 1
```

**board** (should print nothing; if templogd is still there, `kill` it once, it will not come back):

```bash
ps | grep [t]emplogd
```

### Making it permanent (overlay) instead of a quick scp test

`make push` writes into the running root filesystem on the SD card, so it survives a reboot but not a re-flash. To put it into the image, use your overlay `~/mz-overlay` (Buildroot copies it over the root filesystem at the end of the build).

**laptop**:

```bash
mkdir -p ~/mz-overlay/usr/bin ~/mz-overlay/etc/init.d
```

**laptop**:

```bash
install -m 755 solution/templogd ~/mz-overlay/usr/bin/templogd
```

**laptop**:

```bash
install -m 755 solution/S92practice ~/mz-overlay/etc/init.d/S92practice
```

**laptop**:

```bash
install -m 755 ../01-xadc-iio/xadc_read_solution ~/mz-overlay/usr/bin/xadc_read
```

**laptop** (rebuild the image and write the SD card, as usual):

```bash
cd ~/microzed-linux/microzed && make flash
```

For the respawn variant, the overlay must hold a whole `etc/inittab` (it replaces the generated one). Start from the board's current file so the console/getty lines stay right, then add the respawn line:

**laptop**:

```bash
mkdir -p ~/mz-overlay/etc && scp -O root@10.0.0.134:/etc/inittab.orig ~/mz-overlay/etc/inittab
```

**laptop**:

```bash
echo '::respawn:/usr/bin/templogd' >> ~/mz-overlay/etc/inittab
```

In the overlay, have either `S92practice` or the inittab line, not both. To remove a file from the image later, delete it from `~/mz-overlay` **and** `~/br-microzed/target/` (the overlay only adds files).

## Expected output

```
# /etc/init.d/S92practice start
Starting templogd: OK
# /etc/init.d/S92practice start
Starting templogd: already running (pid 412)
# /etc/init.d/S92practice status
templogd is running (pid 412)
# tail -n 4 /var/log/messages
Jan  1 00:12:30 buildroot user.notice templogd: started (pid 412), every 10 s, using /usr/bin/xadc_read
Jan  1 00:12:30 buildroot user.notice templogd: XADC found at:   /sys/bus/iio/devices/iio:device0
Jan  1 00:12:30 buildroot user.notice templogd: Die temperature: 46.9 C   (raw 2600, offset -2219, scale 123.040771484)
Jan  1 00:12:30 buildroot user.notice templogd: VCCINT:          1.001 V   (raw 1367, scale 0.732421875)
# /etc/init.d/S92practice stop
Stopping templogd: stopped process in pidfile '/var/run/templogd.pid' (pid 412)
OK
```

- The date is 1 January 1970 if the board has no network time (no clock battery). The host name is whatever `/etc/hostname` says.
- The "stopped process in pidfile" line comes from start-stop-daemon itself.
- The exact syslog line format depends on syslogd options; the `templogd:` tag is what to look for.

## Check yourself

1. In `S92practice stop`, why wait until the process is gone before removing the pid file? What would `restart` do without the wait?
2. Write `1` into `/var/run/templogd.pid` and run `status`. A version that only checks `kill -0 $PID` says "running". Why? Why does the solution's `is_running` not?
3. Rename `S92practice` to `S00practice`. Where do the first log lines go, and why? (Which script starts syslogd?)
4. With the respawn line, replace `/usr/bin/xadc_read` with a missing path in templogd so the script exits at once (`exit 1` after the error). How often does init restart it? BusyBox init has no "respawning too fast" limit (sysvinit has one): what does that do to `/var/log/messages` over a night?
5. Why must templogd not end its main loop with `&` (fork into the background) when it is started by a respawn line?
6. After `kill -9` of the init-script copy, the pid file is still there. What does the next `start` do, and why is that correct?

## Common mistakes

- **`start-stop-daemon -x` with a script.** `-x` compares the program with `/proc/<pid>/exe` and with the first word of `/proc/<pid>/cmdline`. For a shell script these are `/bin/busybox` and `/bin/sh`, never `/usr/bin/templogd`, so a stop with `-x` finds nothing and a start with `-x` does not see the running copy. This is the same family of problem as the stale pid file you met with adcserve. Match by pid file and check `/proc/<pid>/cmdline` yourself.
- **`pidof templogd` prints nothing.** Same reason: the process is `sh` running a script. Use the pid file or `ps | grep [t]emplogd` (the brackets stop grep from matching itself).
- **Daemon that forks under respawn.** init sees its child exit, starts another, which forks and exits... Many copies. Daemons started by init or start-stop-daemon `-b` stay in the foreground.
- **Both methods at once.** Two templogd processes, two lines per reading.
- **Believing the "OK".** With `-b`, start-stop-daemon returns 0 as soon as it is in the background, even if the program does not exist. Check with `status` or `ps`.
- **No `-b` for a program that never ends.** The script never ends either, so `rcS` waits forever: no later script runs, and there is no login on the serial port.
- **Files without the execute bit.** Scripts copied from Windows or with plain `scp` may not be executable: "Permission denied". `make push` runs `chmod 755`.
- **Looking for logs in the wrong place.** `dmesg` shows kernel messages only; `logger` lines are in `/var/log/messages` (syslogd). `logread` needs `CONFIG_LOGREAD` and `syslogd -C`; `journalctl` needs systemd. Neither is on the board.
- **Service vs driver.** `S30myled` loads a kernel *driver* (no process; `rmmod` stops it). `S92practice` starts a user-space *process* (a pid; a signal stops it). Both are "init scripts", but stopping them means different things.
- **Plain `sleep` in a daemon that traps SIGTERM.** The shell runs the trap only after `sleep` ends, so stop takes up to the whole interval. The solution uses `sleep & wait`.

## Sources

- BusyBox example inittab and init behaviour (GitHub mirror of the BusyBox source): https://github.com/mirror/busybox/blob/master/examples/inittab and https://github.com/mirror/busybox/blob/master/init/init.c
- Buildroot's default inittab and BusyBox config (what your image starts from): https://gitlab.com/buildroot.org/buildroot/-/tree/master/package/busybox (files `inittab`, `busybox.config`, `S01syslogd`, `busybox.mk`)
- Bootlin "Embedded Linux system development" (BusyBox init, root filesystem): https://bootlin.com/training/embedded-linux/
