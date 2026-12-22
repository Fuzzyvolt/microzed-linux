# 02: GPIO from user space with libgpiod

**Start here:** [`visual/gpio-lines.html`](../../visual/gpio-lines.html). One page with the picture, an example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

Two small programs with libgpiod v1 (the version on the board):
- (a) `blink`: blink LED D3 ten times.
- (b) `button`: wait for PB1 edges with `poll()` and print them with their timestamp.

Then, optional, the same with libgpiod v2 (`solution_v2.c`), which you would meet on newer systems.

What was tested: the starters, the v1 solutions and the example were built for 32-bit ARM (Ubuntu's gcc 13.3, libgpiod 1.6.3) and run on an emulated Zynq board (QEMU, Linux 6.8) with simulated pins (gpio-sim). They behave as described below, also when a line is busy. `gpio-sim.sh` worked there too, without its `modprobe` line. **Not tested:** Buildroot's compiler, the real board, and `solution_v2.c`, which was only syntax-checked against the v2 header.

## Concept

A GPIO line belongs to one owner at a time. The kernel's GPIO character device (`/dev/gpiochip0`) lets a program *request* lines; the request holds them until the program releases them or exits.

```
 blink / button (user space)
    |  libgpiod: gpiod_line_request_output(), gpiod_line_set_value() ...
    v
 ioctl() on /dev/gpiochip0  ---> gpiolib (kernel) ---> zynq_gpio driver ---> MIO47 / MIO51
                                    ^
 myled_irq driver --- gpiod_get() --+   (at boot it already owns 47 and 51)
```

Two owners cannot hold the same line. At boot `S30myled` loads `myled_irq`, which owns lines 47 and 51. Your program gets "Device or resource busy" (`EBUSY`) until you stop it.

How a button event reaches your program:

```
 PB1 pressed -> MIO51 goes 0->1 -> GPIO interrupt -> gpiolib timestamps it
   -> event queued on the request's file descriptor -> fd becomes readable
   -> poll() returns -> gpiod_line_event_read() takes one event off the queue
```

`poll()` sleeps without using the CPU until the fd is readable or the timeout runs out. That is the same mechanism your `/dev/mybutton` driver offers with its `.poll` method, seen from the other side.

## What to write

(a) `blink.c`: open the chip, get line 47, request it as an output, toggle it 10 times, release.

(b) `button.c`: request line 51 for both-edge events, get the event fd, loop on `poll()`, read and print each event, count rising edges, stop after 5.

Model solutions: `blink_solution.c`, `button_solution.c`. Both take optional arguments `[chip-name] [line]`, so they also run on a simulated chip (see the end).

## Build and run

**board** (free the LED and button lines):

```bash
/etc/init.d/S30myled stop
```

**laptop**:

```bash
cd ~/microzed-linux/practice/linux/02-gpio-libgpiod && make push
```

**board**:

```bash
/root/ex02/blink
```

**board**:

```bash
/root/ex02/button
```

While a program runs, look at the owner of the lines from a second SSH session:

**board**:

```bash
gpioinfo gpiochip0 | grep -E 'line +(47|51):'
```

The solutions, to compare:

**laptop**:

```bash
make push-solution
```

**board**:

```bash
/root/ex02/button_solution
```

When you are done, give the lines back to the driver:

**board**:

```bash
/etc/init.d/S30myled start
```

## Expected output

`blink`: the LED blinks 10 times at 2 Hz, then:

```
Blinking gpiochip0 line 47, 10 times
Done
```

`button` (timestamps are seconds since boot, CLOCK_MONOTONIC; yours differ):

```
Waiting for PB1 (gpiochip0 line 51). 5 presses to exit.
412.118306240  rising  (pressed)
412.263570900  falling (released)
no edge in 10 s, still waiting
425.902113520  rising  (pressed)
425.902140110  falling (released)
425.902161870  rising  (pressed)
426.040488650  falling (released)
...
Counted 5 rising edges, bye
```

The three edges within 50 µs at 425.90 are contact bounce: one press can count as two. `myled_irq` debounces in the driver (20 ms); this program does not.

`gpioinfo` while `button` runs (v1 format, roughly):

```
	line  47:      unnamed       unused   input  active-high
	line  51:      unnamed "ex02-button" input active-high [used]
```

With `myled_irq` still loaded you get instead:

```
line 51 is busy: run /etc/init.d/S30myled stop first
```

## Check yourself

1. Start `button` in one SSH session and `blink` in another. Both work. Why? Now start two `button` programs. What does the second one print?
2. Kill `blink` with Ctrl-C while the LED is on. Does the LED stay on? Who releases the line when a process dies without calling `gpiod_line_release()`?
3. Set `POLL_TIMEOUT_MS` to -1. What changes? And 0?
4. Press PB1 several times quickly, then let `button` run. Do you get all edges, or are some lost? (The kernel queue has a limited size.)
5. Add debouncing in user space: ignore a rising edge that comes less than 20 ms after the previous edge (use the event timestamps, not the time you read them). Why use the timestamps?
6. `myled_irq` and `button` both react to PB1. Which one would you choose for a product, and why? (Think: who else needs the button, what happens when the program crashes, where debouncing belongs.)

## Common mistakes

- **Forgetting `S30myled stop`.** You get `EBUSY`. And forgetting `S30myled start` afterwards: the web page LED buttons stop working because `/dev/myled` is gone.
- **Service vs driver.** `S30myled` is not a service that "uses" the LED; it only loads the `myled_irq` *driver*, and the driver owns the lines. Stopping the script unloads the driver (`rmmod`); there is no process to kill.
- **Calling `gpiod_line_event_read()` without `poll()`.** It blocks until an event comes; that is fine in a simple loop but you cannot add a timeout or watch a second fd. `poll()` gives you both.
- **Treating one rising edge as one press.** Mechanical buttons bounce. Debounce by time.
- **Mixing v1 and v2.** The header is called `gpiod.h` in both, the functions are different. The board has v1; `solution_v2.c` does not compile there.
- **Expecting `journalctl`.** BusyBox has no journalctl. Kernel messages (gpiolib, myled_irq) are in `dmesg`; this program prints to its own stdout.

## Optional: libgpiod v2

libgpiod 2.x is a different API. The board cannot use it: Buildroot hides `libgpiod2` because the toolchain kernel headers are older than 5.10 (see the project notes). It is still worth reading, because newer distributions and Yocto layers ship v2.

| What | v1 (board) | v2 |
|---|---|---|
| Open the chip | `gpiod_chip_open_by_name("gpiochip0")` | `gpiod_chip_open("/dev/gpiochip0")` (path) |
| Pick a line | `gpiod_chip_get_line(chip, 47)` returns a line object | no line object: offsets go into a line config |
| Make it an output | `gpiod_line_request_output(line, consumer, 0)` | `gpiod_line_settings_set_direction(s, GPIOD_LINE_DIRECTION_OUTPUT)` + `gpiod_line_settings_set_output_value(s, GPIOD_LINE_VALUE_INACTIVE)` |
| Input with both edges | `gpiod_line_request_both_edges_events(line, consumer)` | `..._set_direction(s, GPIOD_LINE_DIRECTION_INPUT)` + `gpiod_line_settings_set_edge_detection(s, GPIOD_LINE_EDGE_BOTH)` |
| Apply settings to lines | (part of the request call) | `gpiod_line_config_add_line_settings(cfg, offsets, n, s)` |
| Consumer name | argument of each request call | `gpiod_request_config_set_consumer(rcfg, "name")` |
| Request | one call per line | `gpiod_chip_request_lines(chip, rcfg, cfg)`: one request for many lines |
| Set a value | `gpiod_line_set_value(line, 1)` | `gpiod_line_request_set_value(req, 47, GPIOD_LINE_VALUE_ACTIVE)` |
| Event fd for `poll()` | `gpiod_line_event_get_fd(line)` | `gpiod_line_request_get_fd(req)` |
| Read events | `gpiod_line_event_read(line, &ev)`: one event | `gpiod_line_request_read_edge_events(req, buf, n)`: up to n, into a `gpiod_edge_event_buffer_new(n)` buffer |
| Look at one event | `ev.event_type`, `ev.ts` (struct timespec) | `gpiod_edge_event_buffer_get_event(buf, i)`, then `gpiod_edge_event_get_event_type()`, `..._get_timestamp_ns()` (u64), `..._get_line_offset()` |
| Rising edge constant | `GPIOD_LINE_EVENT_RISING_EDGE` | `GPIOD_EDGE_EVENT_RISING_EDGE` |
| Release | `gpiod_line_release(line)` | `gpiod_line_request_release(req)` |
| Tools | `gpioset gpiochip0 47=1`, `gpiomon gpiochip0 51` | `gpioset -c gpiochip0 47=1`, `gpiomon -c gpiochip0 51` (check `--help`) |

The idea behind v2: describe *what you want* (settings → config), then make one request that holds all the lines. `solution_v2.c` requests the LED and the button together and toggles the LED on each press.

### Running it on the Mint laptop with gpio-sim

Two things are needed, and the first one is the blocker:

1. **libgpiod 2.x headers.** Mint 22 is based on Ubuntu 24.04 (noble), whose `libgpiod-dev` is **1.6.3**: v1 only. Check what your apt offers before anything else:

   **laptop**:

   ```bash
   apt-cache policy libgpiod-dev
   ```

   If it says 1.6.x, v2 would mean building libgpiod 2.x from source (a download from kernel.org, your call). Newer Ubuntu releases (25.04 and later) ship 2.2.x.

2. **The `gpio-sim` kernel module** (a fake GPIO chip you drive from sysfs). Check that your kernel has it:

   **laptop**:

   ```bash
   grep GPIO_SIM /boot/config-$(uname -r)
   ```

Even with only libgpiod 1.6 on Mint, gpio-sim lets you run the **v1** solutions on the laptop, which is a quick way to test without the board. Installing `libgpiod-dev` and `gpiod` from apt is an install: your decision.

**laptop** (create the simulated chip; it prints the chip name and the sysfs paths):

```bash
sudo sh gpio-sim.sh up
```

**laptop** (v1 solutions for the laptop; use the chip name `up` printed, for example gpiochip1):

```bash
make native && sudo ./button_native gpiochip1 1
```

**laptop** (second terminal: "press" and "release" the button; use the path `up` printed):

```bash
echo pull-up | sudo tee /sys/devices/platform/gpio-sim.0/gpiochip1/sim_gpio1/pull
```

**laptop**:

```bash
echo pull-down | sudo tee /sys/devices/platform/gpio-sim.0/gpiochip1/sim_gpio1/pull
```

With libgpiod 2.x installed, the v2 solution takes a path and two offsets:

**laptop**:

```bash
make v2 && sudo ./button_v2 /dev/gpiochip1 0 1
```

**laptop** (the LED line after a press):

```bash
cat /sys/devices/platform/gpio-sim.0/gpiochip1/sim_gpio0/value
```

**laptop** (remove the simulated chip):

```bash
sudo sh gpio-sim.sh down
```

Not verified: that Mint's kernel has `CONFIG_GPIO_SIM=m` and `CONFIG_GPIO_CDEV_V1=y` (libgpiod 1.6 needs the v1 uAPI). The `grep` above tells you.

## Sources

- libgpiod v1.6 API (header with the doc comments): https://git.kernel.org/pub/scm/libs/libgpiod/libgpiod.git/tree/include/gpiod.h?h=v1.6.x
- libgpiod v2 documentation: https://libgpiod.readthedocs.io/
- gpio-sim: https://docs.kernel.org/admin-guide/gpio/gpio-sim.html
- GPIO character device uAPI: https://docs.kernel.org/userspace-api/gpio/chardev.html
- Ubuntu noble libgpiod-dev version: https://packages.ubuntu.com/noble/libgpiod-dev
- Bootlin "Embedded Linux system development": https://bootlin.com/training/embedded-linux/
