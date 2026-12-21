# 06: Button interrupt, event queue, blocking read, poll and ioctl

**Start here:** [`visual/driver-irq.html`](../../visual/driver-irq.html). One page with the picture, an example driver explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

A platform driver `pbutton` for button PB1. The interrupt has two halves: a hard handler that takes the time, and a thread that debounces. Each press goes into a small queue (`kfifo`). User space gets the presses from `/dev/pbutton`: a `read()` that sleeps until a press comes, `poll()` with a timeout, and `ioctl()` commands for the counters and the debounce time.

This is your `myled_irq` `/dev/mybutton`, rebuilt step by step, with three new things: a hard handler next to the thread, a spinlock instead of 04's mutex, and ioctl.

Compiled, and run in an emulator, not on the board. What was checked (in the session that wrote it, no board, no Buildroot tree):
- Starter and solution build with no warnings (`W=1`, `-Werror`, and `sparse`) against Linux 6.8 for 32-bit ARM (`multi_v7_defconfig`, which includes the Zynq), and against the x86-64 headers of 6.8 and 6.17. The APIs used are the same in 6.8 and 6.17 (see "Version notes").
- Starter and solution were **run** in QEMU (x86-64, 2 CPUs, Linux 6.8 with lockdep and `CONFIG_DEBUG_ATOMIC_SLEEP`), with a simulated GPIO line (`gpio-sim`) as the button and `driver_override` instead of a device tree node. Solution: the 10 selftest checks pass, presses, bounce, a full queue (`lost 4` after 20 presses), two readers and `od` of one event behave as described below, no lockdep or "sleeping in atomic" warnings. Starter: exactly the 8 selftest failures listed under "Expected output".
- Later, starter and solution were also built and **run** for 32-bit ARM with Linux 6.12.70 (kernel.org, not the board's linux-xlnx) in QEMU (2 CPUs, lockdep and `CONFIG_DEBUG_ATOMIC_SLEEP`), with a real device tree node and `gpio-sim` as the button. Solution: the 10 selftest checks pass, 3 of 3 presses arrive, no lockdep warning. Starter: the same 8 selftest failures.
- `example/example.c` was built (no warnings with `W=1`) and run on the same emulated ARM board, not on the MicroZed.
- `pbtest.c` builds with no warnings (gcc `-Wall -Wextra`, laptop and ARM). `test.sh` and `add-button-node.sh` pass `sh -n` and shellcheck. `add-button-node.sh` was run on a `zynq-microzed.dtb` built from the 6.8 sources (no phandle on gpio0, so the script added one), not on your `system.dtb`.
- Not tested: the real Zynq GPIO interrupt, real contact bounce, `test.sh` on the board, the `/proc/interrupts` line format. The first `make push` and `test.sh` on the board are the real test.

## Concept

### One press, from the pin to your program

```
 PB1 pressed: MIO51 goes 0 -> 1, then bounces for a few ms
    |
    v
 Zynq GPIO controller -> GIC -> Linux IRQ (gpiod_to_irq() gave its number)
    |
    v
 pbutton_hardirq()            interrupt context, interrupts off: must not sleep
    now = ktime_get_ns()      the time of the first edge
    lock: edges++, edge_ns = now
    return IRQ_WAKE_THREAD
    |   the line stays masked (IRQF_ONESHOT): the bounces wait
    v
 pbutton_thread()             kernel thread "irq/NN-pbutton": may sleep
    msleep(debounce_ms)       the contacts settle
    level = gpiod_get_value_cansleep()
    0 -> 1 ?  lock: presses++, kfifo_put({edge_ns, presses})
    wake_up_interruptible(&wq)
    |   the line is unmasked when the thread returns
    v
 your program, asleep in read() or poll(), wakes up
    lock: kfifo_out() into a kernel array; unlock; copy_to_user()
```

Why two halves:
- The **hard handler** runs at once, with interrupts off on that CPU. It must be short and must not sleep. It is the right place for the timestamp: later, the time is 20 ms late.
- The **thread** is a normal kernel thread. It may sleep: `msleep()`, a mutex, a GPIO on an I2C expander (`_cansleep`). The slow work goes here.
- With `IRQF_ONESHOT` the core keeps the line masked until the thread returns. On the Zynq the GPIO edge interrupts use `handle_level_irq()`, which masks the line first and unmasks it at the end, after the thread for a oneshot IRQ.

When a plain handler (`devm_request_irq()`, no thread) is enough: when nothing needs to sleep. Your pltimer driver only reads and writes registers, so it uses one. Debounce can also work without sleeping: take the first edge and ignore edges for N ms after it (compare timestamps). That fits in a hard handler too. This driver uses "sleep, then read the settled level" because it never counts a glitch, and that needs the thread.

### Who touches what, and which lock

```
                    pb->lock (spinlock) protects:  events (kfifo), presses, edges, lost, edge_ns

 hard handler       spin_lock()          interrupts are already off here
 IRQ thread         spin_lock_irq()      process context, interrupts on
 read(), ioctl()    spin_lock_irq()      process context
 poll(), wait       kfifo_is_empty_spinlocked()   (irqsave inside)
```

Why a spinlock, and not the mutex of exercise 04:
- The hard handler cannot sleep, and `mutex_lock()` may sleep. Data the hard handler touches needs a spinlock.
- In process context, take it with interrupts off (`_irq`). Otherwise one CPU can deadlock on itself:

```
 CPU0: read() takes spin_lock(&pb->lock)       interrupts still on
 CPU0:   PB1 interrupt -> pbutton_hardirq() -> spin_lock(&pb->lock) -> spins
         the holder is the code it interrupted: it never runs again. CPU0 hangs.

 With spin_lock_irq(): the interrupt waits until spin_unlock_irq(), then runs.
```

- Nothing that sleeps between lock and unlock: no `copy_to_user()` (it can fault and sleep), no `msleep()`, no mutex, no `kmalloc(GFP_KERNEL)`. That is why `read()` takes the events into an array on its stack under the lock, and copies them to user space after it.
- `spin_lock_irqsave()` saves and restores the interrupt state. Use it when you don't know whether interrupts are on. Here we know: on in process context, off in the hard handler.
- The thread alone is process context. Between the thread and `read()` a mutex would work. The hard handler is what makes the spinlock necessary.

`debounce_ms` is one aligned 32-bit word, written only by the ioctl. `READ_ONCE()`/`WRITE_ONCE()` are enough for it (no torn value, the compiler cannot cache it). `stable` is used only by the thread, which never runs twice at the same time: no lock.

### Blocking read and the wait queue

```
 read():  queue empty -> wait_event_interruptible(pb->wq, queue not empty)
          sleeps (TASK_INTERRUPTIBLE, no CPU)
 thread:  kfifo_put(); wake_up_interruptible(&pb->wq)
 read():  wakes, checks the condition again, loops, takes the events, returns

 Ctrl-C:  the wait returns -ERESTARTSYS; read() returns -ERESTARTSYS
          the kernel then restarts read() (handler with SA_RESTART)
          or returns -1 with errno EINTR (no SA_RESTART). pbtest checks EINTR.
 O_NONBLOCK and queue empty: return -EAGAIN at once, never sleep.
```

`wait_event_interruptible()` checks the condition before it sleeps and after every wake-up. A press that comes between "queue empty" and "sleep" is not lost.

`read()` returns whole `struct pbutton_event` records (16 bytes: timestamp and count). A buffer smaller than one record gets `-EINVAL`. A binary record is what real event drivers return: the GPIO character device of exercise 02 and the input subsystem both do.

### poll()

```
 poll(fd, POLLIN, 5000 ms)
   -> pbutton_poll(): poll_wait(file, &pb->wq, pt)   registers the queue, does NOT sleep
                      queue not empty ? EPOLLIN : 0
   0: the kernel sleeps on every queue registered, up to 5 s
   wake_up_interruptible(&pb->wq) -> pbutton_poll() runs again -> EPOLLIN -> poll() returns 1
```

The driver's `.poll` never sleeps. It answers "ready now?" and says which wait queue to watch. The sleeping is done by the kernel's `poll()`.

### ioctl numbers

```
 _IOR(0xB9, 1, struct pbutton_count)  = 0x800CB901
    bits 31-30  direction  2 = read (kernel writes, user reads)
    bits 29-16  size       0x00C = 12 bytes
    bits 15-8   type       0xB9  ("magic", one per driver)
    bits 7-0    number     1
```

- `_IO`: no argument. `_IOW`: user space passes data in. `_IOR`: the driver passes data out. `_IOWR`: both.
- The size is part of the number. Change the struct and the number changes: an old program gets `-ENOTTY` instead of a wrong layout.
- The argument is a user pointer (`unsigned long arg`). Use `copy_from_user()`/`copy_to_user()` (they return the bytes **not** copied), or `get_user()`/`put_user()` for one value.
- Unknown command: `-ENOTTY` ("Inappropriate ioctl for device"). `-EINVAL` means "known command, bad argument".
- `0xB9` is not in the kernel's list (`ioctl-number.rst`, 6.12). The definitions are in `pbutton.h`, shared by the driver and `pbtest.c`, like a header in `include/uapi/`.

### The device tree node

```
practice-button {
    compatible = "fabio,practice-button";
    button-gpios = <&gpio0 51 0>;     /* MIO51 = PB1, 0 = active high */
    debounce-interval = <20>;         /* ms, optional */
    status = "okay";
};
```

`button-gpios` gives the driver the GPIO, and `gpiod_to_irq()` turns it into an interrupt. The driver needs both: the interrupt, and the level for the debounce. The other way is `interrupts-extended = <&gpio0 51 3>` (3 = both edges) and `platform_get_irq()`: that gives the interrupt only. The Zynq GPIO node is an interrupt controller (`#interrupt-cells = <2>`), so both work. `debounce-interval` is the name the kernel's `gpio-keys` binding uses.

The board's `/myled` node uses line 51 too. Two nodes may name the same line. Only one driver can hold it: `myled_irq` gets it at boot, so `devm_gpiod_get()` in `pbutton` fails with `-EBUSY` (-16) until you stop it.

## What to write

In `pbutton.c`:
1. TODO 1, `pbutton_hardirq()`: timestamp, count the edge, store the time, under the lock.
2. TODO 2, `pbutton_thread()`: sleep the debounce time, read the level, on a 0 -> 1 change queue an event, wake the readers.
3. TODO 3, `pbutton_read()`: whole events only, the loop with `kfifo_out()` and `wait_event_interruptible()`, `-EAGAIN`, `-ERESTARTSYS`, `copy_to_user()` after the unlock.
4. TODO 4, `pbutton_poll()`: `poll_wait()` and the ready mask.
5. TODO 5, `pbutton_ioctl()`: the four commands, `-EFAULT`, `-EINVAL`, `-ENOTTY`.

Probe, remove, open, the struct and the file_operations table are given. `pbtest.c` (the test program) is given too: read it to see how user space uses your driver.

Model solution: `solution/pbutton.c` (with its own `solution/Makefile`).

Stuck? The page has a hint for each part, then the steps: "Your turn", then "Write it".

## Put the node on the board

Same steps as exercise 05: edit a copy of the `.dtb` on the laptop, replace the file on the boot partition, reboot. Keep the original.

**board** (look for the `devicetree` line; the commands assume `system.dtb`):

```bash
mount /dev/mmcblk0p1 /mnt && cat /mnt/extlinux/extlinux.conf
```

**board** (back up the original once):

```bash
[ -f /mnt/system.dtb.orig ] || cp /mnt/system.dtb /mnt/system.dtb.orig; ls -l /mnt
```

**laptop** (always start from the original):

```bash
cd ~/microzed-linux/practice/linux/06-irq-poll-ioctl && scp -O root@10.0.0.134:/mnt/system.dtb.orig board.dtb
```

**laptop**:

```bash
sh add-button-node.sh board.dtb button.dtb
```

To keep exercise 05's `/practice` node too, use 05's `practice.dtb` as the input instead of `board.dtb`.

**laptop**:

```bash
scp -O button.dtb root@10.0.0.134:/mnt/system.dtb
```

**board**:

```bash
sync && umount /mnt && reboot
```

**board** (after the reboot: the node and the platform device exist, no driver yet):

```bash
ls /proc/device-tree/practice-button/ && ls -l /sys/bus/platform/devices/practice-button
```

To put the original back: `mount /dev/mmcblk0p1 /mnt && cp /mnt/system.dtb.orig /mnt/system.dtb && sync && umount /mnt && reboot`, as in 05.

### Shortcut without a reboot: borrow the /myled node

The `/myled` node already has `button-gpios = <&gpio0 51 0>`. With `driver_override` (exercise 05, step 1 of the matching) `pbutton` can bind to it. It has no `debounce-interval`, so the driver uses 20 ms.

**board**:

```bash
/etc/init.d/S30myled stop; insmod /root/ex06/pbutton.ko && echo pbutton > /sys/bus/platform/devices/myled/driver_override && echo myled > /sys/bus/platform/drivers/pbutton/bind && ls -l /dev/pbutton
```

`test.sh` then works too: it reloads the module, and the override stays on the device. Undo it when you are done, or `myled_irq` cannot bind to its own node:

**board**:

```bash
rmmod pbutton; echo > /sys/bus/platform/devices/myled/driver_override; /etc/init.d/S30myled start
```

## Build and run

**laptop**:

```bash
cd ~/microzed-linux/practice/linux/06-irq-poll-ioctl && make push
```

**board** (stops `myled_irq`, loads your module, runs the checks, asks you to press PB1, starts `myled_irq` again at the end):

```bash
sh /root/ex06/test.sh
```

Without the button steps:

**board**:

```bash
NOPRESS=1 sh /root/ex06/test.sh
```

By hand (board, after `/etc/init.d/S30myled stop` and `insmod /root/ex06/pbutton.ko`):

**board** (the IRQ thread, and the interrupt count):

```bash
ps | grep '[i]rq/.*pbutton'; grep pbutton /proc/interrupts
```

**board** (one raw event: press PB1. Four 32-bit words: timestamp low, timestamp high, count, 0):

```bash
dd if=/dev/pbutton bs=16 count=1 2>/dev/null | od -A n -t u4
```

**board**:

```bash
/root/ex06/pbtest wait 5
```

**board**:

```bash
rmmod pbutton; /etc/init.d/S30myled start
```

The solution, to compare behaviour:

**laptop**:

```bash
make push-solution
```

**board** (copies over the same file name, so `test.sh` loads the solution now):

```bash
sh /root/ex06/test.sh
```

**laptop** (optional, a compile check against the laptop's own kernel headers; the module cannot bind there):

```bash
make native
```

## Expected output

From `test.sh` with the solution (timestamps, IRQ and minor numbers differ; the `/proc/interrupts` line is roughly this):

```
=== 0. free PB1 (myled_irq owns GPIO line 51)
Unloading myled_irq: OK

=== 1. load the module
crw-------    1 root     root       10, 122 Jan  1 00:12 /dev/pbutton
 52:          0          0  zynq-gpio  51 Edge      pbutton

=== 2. checks without pressing (do not touch PB1)
Do not press PB1 during the selftest.
PASS  unknown ioctl -> ENOTTY
PASS  GET_DEBOUNCE
PASS  SET_DEBOUNCE 1001 ms -> EINVAL
PASS  SET_DEBOUNCE 35, GET_DEBOUNCE -> 35
PASS  GET_COUNT with a NULL pointer -> EFAULT
PASS  RESET, then GET_COUNT -> 0 0 0
PASS  read() of 4 bytes -> EINVAL
PASS  poll() 300 ms with no press -> timeout
PASS  O_NONBLOCK read() with no press -> EAGAIN
PASS  blocking read() + signal -> EINTR (driver: -ERESTARTSYS)
all good

=== 3. press PB1 3 times: poll(), read(), event timestamps
Press PB1 3 times (30 s).
press   1  at 812.402117680 s            read 25.8 ms after the edge
press   2  at 813.118930410 s  + 0.717 s  read 23.5 ms after the edge
no press in 5 s, still waiting
press   3  at 819.770215390 s  + 6.651 s  read 22.2 ms after the edge
PASS  GET_COUNT matches the last event
edges 7 for 3 presses, lost 0

=== 4. counters (edges > presses = bounce and releases)
presses 3, edges 7, lost 0, debounce 20 ms
 52:          7          0  zynq-gpio  51 Edge      pbutton

=== 5. debounce 0 ms: press PB1 5 times, slowly
debounce: ok
reset: ok
Press PB1 5 times (30 s).
press   1  at 830.112003250 s            read 0.2 ms after the edge
press   2  at 830.112051870 s  + 0.000 s  read 0.2 ms after the edge
...
presses 5, edges 9, lost 0, debounce 0 ms
debounce: ok

=== 6. kernel messages
[  805.100120] pbutton practice-button: /dev/pbutton ready: IRQ 52, debounce 20 ms
[  812.422301] pbutton practice-button: press 1
...

=== 7. unload
/dev/pbutton is gone

=== give PB1 back to myled_irq
Loading myled_irq: OK

test.sh: all checks passed
```

Notes on the numbers:
- "read 2x ms after the edge": the event carries the time of the first edge (hard handler). The thread sleeps 20 ms before it queues it, and `msleep()` rounds up to whole timer ticks, so 20 to 30 ms. That delay is the price of this debounce.
- `edges` counts every interrupt: press, release and bounce. At least 2 per press. More than 2 means bounce (exercise 02 showed it from user space).
- Step 5, debounce 0: the thread reads the level right after the edge, while the contacts still bounce. A bounce can count as a press: presses 1 and 2 above, 50 µs apart, were one push. Your numbers depend on your button: maybe no double count at all in 5 presses. Try more.
- Two presses within the 5 s `poll()` timeout give no "still waiting" line.

With the **starter** (nothing filled in): probe works and `/dev/pbutton` exists. The selftest passes "unknown ioctl -> ENOTTY" (the default branch is already there) and "poll() ... timeout", and fails the other 8. Step 3 gets no presses.

## Check yourself

1. Return `IRQ_HANDLED` instead of `IRQ_WAKE_THREAD` from the hard handler. What do `edges`, `presses` and `/proc/interrupts` show after 3 presses?
2. Remove `IRQF_ONESHOT`. The thread sleeps 20 ms; what happens to the bounce edges during that sleep now? Does the press count change? Does `edge_ns` still hold the first edge's time when the thread reads it?
3. In `read()`, use `spin_lock()` instead of `spin_lock_irq()`. Describe the sequence on one CPU that hangs the board. Why would it work almost every time in a test?
4. Move `copy_to_user()` inside the locked part of `read()`. What can go wrong? (Which kernel option makes the kernel print a warning about it: `CONFIG_DEBUG_ATOMIC_SLEEP`.)
5. Run `pbtest wait 2` in two SSH sessions and press 4 times. Who gets which press? `/dev/mybutton` gives every press to every reader (one counter per open file). Which do you want for a product with one consumer? With several? (`pbtest` assumes it is the only reader, so it prints "count jumped" here: expected.)
6. Press 20 times while nobody reads, then read. How many events come back, and what does `lost` say? This driver drops the newest event when the queue is full. When would you rather drop the oldest? (`pbtest wait 16` then reports a FAIL: the counter says 20, the last event 16. Expected.)
7. An unknown ioctl returns `-ENOTTY`. What does `perror()` print for it? Why not `-EINVAL`?
8. `struct pbutton_event` has a `reserved` field. Remove it: how big is the struct on the 32-bit ARM board, on x86-64, and on 32-bit x86 (where a `u64` is 4-byte aligned)? Why does that matter for a format that user space and the kernel share?
9. The event reaches your program 20 ms after the edge. How would you report a press within microseconds and still not count bounces? (Hint: accept the first edge, then ignore edges for N ms. Which half of the handler can do that alone?)

## Common mistakes

- **Forgetting `/etc/init.d/S30myled stop`.** Probe fails: `dmesg` says "cannot get button-gpios ... -16". `test.sh` stops it for you. Starting `S30myled` while `pbutton` is loaded fails the same way the other way round.
- **Sleeping in the hard handler.** `msleep()`, `mutex_lock()`, `gpiod_get_value_cansleep()`, `copy_to_user()`: "BUG: scheduling while atomic", or a hang. All of these belong in the thread or in `read()`.
- **`spin_lock()` in process context on data the hard handler also locks.** Works for a long time, then one CPU deadlocks on itself.
- **`copy_to_user()` under a spinlock.** It may fault and sleep. Copy to a kernel buffer under the lock, copy to user space after.
- **Checking the queue with `if`, then sleeping.** A press between the check and the sleep is missed, and the reader sleeps until the next one. `wait_event_interruptible()` checks and sleeps the safe way.
- **Not looping after the wake-up.** Another reader may have taken the event. `kfifo_out()` then returns 0; returning that 0 tells the caller "end of file".
- **Returning 0 after a signal.** `cat` and `read()` loops treat 0 as end of file. Return `-ERESTARTSYS`.
- **No `poll_wait()` in `.poll`.** `poll()` in user space then sleeps the whole timeout even after a press: nobody wakes it.
- **No `wake_up_interruptible()` in the thread.** Readers sleep until a signal.
- **`-EINVAL` for an unknown ioctl.** The convention is `-ENOTTY`. And `copy_*_user()` returns a byte count, not `-EFAULT`: test it and return `-EFAULT` yourself.
- **Requesting the IRQ before the lock, wait queue and kfifo are initialized.** The interrupt can fire inside `devm_request_threaded_irq()`. Probe initializes everything first (given).
- **Driver name equal to the node name.** The bus matches them by name (exercise 05). The driver is `pbutton`, the node `practice-button`.
- **Service vs driver.** No process sits behind `/dev/pbutton`. The kernel thread `irq/NN-pbutton` belongs to the interrupt, not to a service. Stop it with `rmmod`.
- **Looking for messages with `journalctl`.** BusyBox has none. Kernel messages: `dmesg`.

## Version notes

- `.remove` returns void since 6.11 (int before). The `#if LINUX_VERSION_CODE` keeps it building on both.
- `no_llseek` was removed in 6.12. A stream device calls `stream_open()` in `.open` and sets no `.llseek`.
- `kfifo_is_empty_spinlocked()`, `compat_ptr_ioctl()` (5.5), `EPOLLIN`/`__poll_t` (4.16) and `dev_err_probe()` (5.9) are in the 6.8 and 6.17 headers, so in 6.12 too.
- Unbinding the device (sysfs `unbind`) while a program has `/dev/pbutton` open is not handled: the memory is freed under the sleeping reader. `rmmod` is safe: the open file holds the module (`.owner = THIS_MODULE`). Real drivers handle this with a reference count or `misc_deregister()` plus a "gone" flag that wakes and fails the readers.

## Sources

- Interrupt handling, threaded handlers: https://docs.kernel.org/core-api/genericirq.html and `request_threaded_irq()` in https://elixir.bootlin.com/linux/v6.12/source/kernel/irq/manage.c
- Locking (spinlock vs mutex, `_irq`, `_irqsave`): https://docs.kernel.org/kernel-hacking/locking.html
- kfifo: https://elixir.bootlin.com/linux/v6.12/source/include/linux/kfifo.h
- Wait queues and `wait_event_interruptible()`: https://elixir.bootlin.com/linux/v6.12/source/include/linux/wait.h
- ioctl: https://docs.kernel.org/driver-api/ioctl.html and the number list https://docs.kernel.org/userspace-api/ioctl/ioctl-number.html
- GPIO consumer API (`gpiod_to_irq`, `_cansleep`): https://docs.kernel.org/driver-api/gpio/consumer.html
- Zynq GPIO driver (edge IRQs use `handle_level_irq`): https://elixir.bootlin.com/linux/v6.12/source/drivers/gpio/gpio-zynq.c
- gpio-keys binding (`debounce-interval`): https://elixir.bootlin.com/linux/v6.12/source/Documentation/devicetree/bindings/input/gpio-keys.yaml
- Linux Device Drivers, 3rd ed., chapters 6 (ioctl, blocking I/O, poll) and 10 (interrupts), old APIs but the same ideas: https://lwn.net/Kernel/LDD3/
- Bootlin "Linux kernel and driver development" (interrupts, locking, sleeping): https://bootlin.com/training/kernel/
