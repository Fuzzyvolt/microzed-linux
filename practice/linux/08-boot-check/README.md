# 08: Check the boot files before the board does

**Start here:** [`visual/boot-chain.html`](../../visual/boot-chain.html). One page with the picture, an example program explained line by line, practice questions, and hints for each function. Open it in a browser, on the laptop or the phone.

From the power switch to the login, five programs start each other:

```
ROM --> SPL ------> U-Boot -----> kernel ---> init --> login
        boot.bin    u-boot.img    uImage      /sbin/init
        \_____ SD card, partition 1 ____/     partition 2
```

If one file is bad, the board stops there. You write a program that looks at the files on the laptop, and says where the boot would stop.

You don't need the board for the exercise. The checks run on the laptop.

## What to write

In `exercise.c` (the file formats, and what each function must do, are in `boot_check.h`):

- `uimage_check`: is this a complete, undamaged kernel file?
- `conf_get`: one line of `extlinux.conf`
- `cmdline_get`: one word of the kernel's command line
- `boot_check`: at which link does the chain break first?

`crc32.c` and `main.c` are given.

## Run

**laptop**: the checks

```bash
cd ~/microzed-linux/practice/linux/08-boot-check && make
```

**laptop**: your program with the files of your own Buildroot build. It only reads them.

```bash
make run
```

**laptop**: the lesson's example, a tiny init, in a small world of its own. It asks for your password. `exit` ends it, and `Hangup` at the end is normal.

```bash
make example
```

## Expected output

`make solution` ends with `65 of 65 checks passed - all good.`

`make run` prints something like this (name and size are different):

```
kernel:      /uImage
device tree: /system.dtb
  "Linux-6.12.60", 4567890 bytes, goes to 0x00008000
console:     ttyPS0,115200
root:        /dev/mmcblk0p2, waits for the card

looks good: U-Boot can load it, and the kernel knows its root= file system
```

## Boot by hand

Here you do U-Boot's work yourself, and start the example instead of `/sbin/init`. Nothing is written to the SD card's boot files: after a restart, everything is as before.

**laptop**: copy the example to the board

```bash
make push-example
```

**laptop**: connect to the serial port, and log in there

```bash
picocom -b 115200 /dev/ttyUSB0
```

**board**, in that window:

```bash
reboot
```

Press a key while U-Boot counts down (`Hit any key to stop autoboot`). You get the prompt `Zynq>`. Then, one line at a time:

**board, in U-Boot**: what's on partition 1?

```
ls mmc 0:1
```

**board, in U-Boot**: load the kernel and the device tree into memory

```
load mmc 0:1 ${kernel_addr_r} uImage
```

```
load mmc 0:1 ${fdt_addr_r} system.dtb
```

**board, in U-Boot**: the kernel's command line, with `init=` at the end. This is one line.

```
setenv bootargs console=ttyPS0,115200 root=/dev/mmcblk0p2 rw rootwait init=/root/ex08/example
```

**board, in U-Boot**: go

```
bootm ${kernel_addr_r} - ${fdt_addr_r}
```

After the kernel's messages:

```
Hello from process 1
Got: console=ttyPS0,115200 root=/dev/mmcblk0p2 rw rootwait init=/root/ex08/example
sh: can't access tty; job control turned off
~ #
```

Try `ps`: number 1 is `/root/ex08/example`. There's no network, no web page, and no login, because nobody started them. The line about the tty is normal: Ctrl-C doesn't work in this shell. `exit` restarts the board, and it boots as usual. Always leave with `exit`, because it saves the files first.

Don't type `saveenv`. It would store your changes in the flash chip.

What was tested: the checks with the model solution on Ubuntu 24.04, and 30 typical mistakes, which were all caught. The whole chain from the SPL to the login, booting by hand, and each kind of bad file ran on an emulated Zynq board (QEMU) with U-Boot 2025.01 and Linux 6.8. **Not tested:** the real board, its ROM, AMD's own versions of U-Boot and Linux, and Buildroot's compiler.

## Common mistakes

- **The CRC of the header doesn't fit.** Its own 4 bytes count as 0 while it's calculated. Work on a copy: the file must not change.
- **`size + 64 > len`.** A damaged size near 4 GB wraps around, and the sum is small on a 32-bit CPU. Compare `size` with `len - 64`.
- **The CRC of everything after the header.** Only `size` bytes count. There may be more behind them.
- **`strstr(line, "root")`.** It also finds `rootwait`. Compare whole words.
- **Stopping at the first `root=`.** The kernel takes the last one.
- **A name of 32 letters.** It has no `\0` in the file.

## Check yourself

1. The board prints nothing at all. Which two things do you check first?
2. Why can't the ROM load U-Boot directly?
3. `unknown-block(0,0)` or `unknown-block(179,2)`: what's the difference, and what do you check for each?
4. You want to try a new kernel on a board that nobody can reach. What must be in place before you do it? (The page's “At work” part has the answer.)
5. Anyone with a serial cable gets a root shell with `init=/bin/sh`. What would you change in a product?

Reference: `doc/usage/cmd/bootm.rst` and `doc/develop/distro.rst` in U-Boot's source, `Documentation/admin-guide/kernel-parameters.txt` in the kernel's, and the man pages `init(1)`, `fork(2)`, `execl(3)`, `wait(2)`, `reboot(2)`.
