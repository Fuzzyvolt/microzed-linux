# Embedded Linux practice on the MicroZed

Eight short exercises, each in its own folder, from user space down to a device tree driver. Each folder has a README (concept first, then what to write, commands, expected output, questions, common mistakes), a starter file with `TODO`s that already compiles, a model solution, and a Makefile.

| # | Folder | You write | Runs as |
|---|---|---|---|
| 01 | `01-xadc-iio/` | C program: find the XADC by name in IIO sysfs, print °C and VCCINT | user program |
| 02 | `02-gpio-libgpiod/` | blink LED D3; wait for PB1 edges with `poll()` (libgpiod v1); optional v2 port | user program |
| 03 | `03-init-script/` | `/etc/init.d/S92practice` for a small logging daemon, then the `inittab` respawn alternative | shell scripts |
| 04 | `04-misc-driver/` | misc character driver `/dev/practice`: read/write, `*ppos`, `copy_*_user`, mutex | kernel module |
| 05 | `05-platform-driver-dt/` | platform driver bound by a device tree node, probe reads properties | kernel module + `.dtb` edit |
| 06 | `06-irq-poll-ioctl/` | PB1 interrupt: hard handler + IRQ thread with debounce, spinlock-protected kfifo of events, blocking `read()`, `poll()`, `ioctl()` | kernel module + `.dtb` edit |
| 07 | `07-tcp-server/` | a small TCP server for the temperature: a thread per client, a mutex for the newest sample, lines that arrive in pieces | user program, with checks on the laptop |
| 08 | `08-boot-check/` | a checker for the boot files: `uImage`, `extlinux.conf`, the kernel's command line. And then you boot the board by hand | on the laptop |

Do them in order, but 08 fits best between 02 and 03. 03 uses the program from 01. 04 is the first kernel module; 05 adds the device tree on top of it; 06 adds an interrupt, a wait queue, `poll()` and `ioctl()` to 05.

## Before you start

- The board is booted and on the network at `10.0.0.134` (change with `BOARD=...` on any `make` command).
- SSH works without a password from the laptop. If `make push` asks for one:

  **laptop**:

  ```bash
  ssh-copy-id root@10.0.0.134
  ```

- The Buildroot build in `~/br-microzed` is complete (the cross compiler `~/br-microzed/host/bin/arm-linux-gcc` and the kernel tree in `~/br-microzed/build/linux-*` exist). The module Makefiles use the same pattern as `microzed/modules/hello/Makefile`.
- Get the files:

  **laptop**:

  ```bash
  cd ~/microzed-linux && git pull
  ```

Every Makefile has the same targets:
- `make`: build your version (the starter you edit). In 07 and 08, `make` runs the checks on the laptop instead, and `make solution` does the same with the model solution.
- `make solution`: build the model solution instead
- `make push-example`: build the lesson's example and copy it to the board, as `/root/exNN/example` (01, 02, 07 and 08), as `/root/ex03/logweb` (03) or into the folder `/root/exNN/example/` (04, 05 and 06). In 01, 07 and 08, `make example` runs it on the laptop. The lesson pages are in [`../visual/`](../visual/README.md), with the hints: start there if the topic is new.
- `make push` / `make push-solution`: build, then `scp -O` to the board, into `/root/exNN/` (03 installs into `/usr/bin` and `/etc/init.d`, and 08 has nothing to push but the example)

## GPIO ownership (exercise 02)

At boot, `S30myled` loads the `myled_irq` driver, which owns LED D3 (line 47) and PB1 (line 51). A user program cannot request those lines while the driver holds them ("Device or resource busy"). Before exercise 02:

**board**:

```bash
/etc/init.d/S30myled stop
```

After it (the web page LED buttons need the driver):

**board**:

```bash
/etc/init.d/S30myled start
```

## Comparing with the solution

User programs (the solution sits next to the starter):

**laptop**:

```bash
cd ~/microzed-linux/practice/linux/01-xadc-iio && diff -u xadc_read.c solution.c
```

Kernel modules (the solution is in its own folder, because Kbuild builds one folder at a time):

**laptop**:

```bash
cd ~/microzed-linux/practice/linux/04-misc-driver && diff -u practice.c solution/practice.c
```

Run your version first and compare its behaviour with the README's "Expected output"; read the diff after.

## Logs on this board

- Kernel messages (`pr_info`, `dev_info`, driver errors): `dmesg`.
- User-space `logger` messages: `/var/log/messages` (BusyBox syslogd, started by `S01syslogd`). Use `tail`. `logread` is not in Buildroot's default BusyBox config.
- There is no `journalctl` (that is systemd; this board runs BusyBox init).

## What could not be tested

The kit was written without the board and without your Buildroot tree. In detail:
- **Nothing has run on the real board**, and nothing was built with Buildroot's compiler and kernel tree. The first `make` on the laptop is the real compile test.
- 04, 05 and 06: the starters, solutions and examples were built for 32-bit ARM against Linux 6.12.70, and run on an emulated ARM board (QEMU).
- 01: run on the laptop against a fake IIO tree (`make native`), and on an emulated Zynq board (QEMU, Linux 6.8) with the real XADC driver. The emulated sensor always gives 0.
- 02: the libgpiod v1 programs ran on the same emulated board with simulated pins (gpio-sim), not on GPIO hardware. The v2 program was only syntax-checked.
- 03: ran on the same emulated board with BusyBox 1.37.0 as the first process, built with Buildroot's settings: at boot, by hand, with respawn, and with syslogd.
- 07: the checks run on the laptop. They, the server and the example also ran on the emulated Zynq board, over its internal network only.
- 08: the checks run on the laptop. The boot chain, and booting by hand, ran on the emulated Zynq board with U-Boot 2025.01 and Linux 6.8, not with AMD's versions of them.
- 05: `add-practice-node.sh` tested on a small test `.dtb`, not on the board's `system.dtb`. The `.dtb` file name (`system.dtb`) is Buildroot's default for Zynq; check your `extlinux.conf`.
- Board facts taken from Buildroot's defaults, not from your board: `S01syslogd` present, no `logread`, `FEATURE_KILL_REMOVED=y`. The first command of exercise 03 checks them.

## Further reading

- Bootlin, free training material (slides and labs): "Embedded Linux system development", https://bootlin.com/training/embedded-linux/ and "Linux kernel and driver development", https://bootlin.com/training/kernel/
- Kernel driver model: https://docs.kernel.org/driver-api/driver-model/index.html
- IIO sysfs ABI: https://www.kernel.org/doc/Documentation/ABI/testing/sysfs-bus-iio
- libgpiod: v2 docs https://libgpiod.readthedocs.io/, v1 header https://git.kernel.org/pub/scm/libs/libgpiod/libgpiod.git/tree/include/gpiod.h?h=v1.6.x
- gpio-sim: https://docs.kernel.org/admin-guide/gpio/gpio-sim.html
