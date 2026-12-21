# 05: Platform driver matched by the device tree

**Start here:** [`visual/device-tree.html`](../../visual/device-tree.html). One page with the picture, the example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

A platform driver `dtpractice` that binds to a device tree node with `compatible = "fabio,practice"`, reads two properties in `probe()`, logs them, and shows them in sysfs. Then you break the match on purpose, from the device tree side and from the driver side, to see what happens when it fails.

The model solution, the starter and the example were built without warnings for 32-bit ARM against Linux 6.12.70 and run in QEMU (an emulated ARM board). Not on the MicroZed, not with the Buildroot tree (so `make push` itself is untested), and not with the real `system.dtb`. In QEMU, all of (a) to (c) below gave the expected output, and so did the starter; (d) was only tried with the starter's wrong string. The APIs were checked against the 6.12 sources: `struct platform_driver` (`.remove` returns void since 6.11), `device_property_read_string`/`_u32`, `platform_match()`, the device creation code in `drivers/of/platform.c`. `add-practice-node.sh` was run on the laptop side (WSL, dtc 1.5) against a small test `.dtb`: it adds the node, `COMPAT`/`STATUS` work, and it refuses to overwrite its input. The `.dtb` files it makes from QEMU's own tree boot there.

## Concept

Two halves meet on the platform bus: a *device* (made from the device tree at boot) and a *driver* (your module).

```
 boot
  U-Boot loads system.dtb --> kernel reads it
     of_platform_populate(): every child of / that has a "compatible"
     and is not status = "disabled" becomes a platform device:
        /practice  -->  /sys/bus/platform/devices/practice
                        (it waits there, without a driver)

 insmod dtpractice.ko --> platform_driver_register()
     the bus tries each device against the new driver, platform_match():
        1. driver_override (a sysfs file, empty by default)
        2. of_match_table: node "compatible" == "fabio,practice" ?
        3. ACPI (not on ARM boards)
        4. id_table (none here)
        5. last resort: device name == driver name ?
     match --> dtpractice_probe(pdev)
                 reads practice,greeting and practice,repeat
                 logs, sets drvdata
               --> sysfs files greeting, repeat appear (driver's dev_groups)

 rmmod (or unbind) --> dtpractice_remove() --> devm_ memory freed
```

The node:

```
practice {
    compatible = "fabio,practice";
    practice,greeting = "Hello from the device tree";
    practice,repeat = <3>;
    status = "okay";
};
```

`compatible` names the hardware, not the driver: any driver listing that string can bind. Real bindings prefix their own properties with the vendor (`fabio,greeting`); this exercise uses `practice,` to make the two kinds of name easy to tell apart.

Your myled-irq driver works the same way (`microzed,myled` node, `post-image-dt.sh`). The difference here: you change the node by hand on the board, without rebuilding the image, so you can break it and put it back quickly.

## What to write

In `dtpractice.c`:
1. TODO 1: the compatible string in `dtpractice_of_match`.
2. TODO 2: read `practice,greeting` (required: fail the probe with `dev_err_probe()` if missing).
3. TODO 3: read `practice,repeat` (optional: default 1).
4. TODO 4: log the greeting `repeat` times, at most 5.

The sysfs part and `.remove` are given. Model solution: `solution/dtpractice.c` (with its own `solution/Makefile`).

Stuck? The page has a hint for each TODO, then the steps: "Your turn", then "Write it".

## Put the node on the board

You edit a copy of the board's `.dtb` on the laptop, then replace the file on the SD card's boot partition (FAT, `/dev/mmcblk0p1`). Always keep the original next to it.

**board** (is the boot partition already mounted? usually not):

```bash
mount | grep mmcblk0p1
```

**board**:

```bash
mount /dev/mmcblk0p1 /mnt && cat /mnt/extlinux/extlinux.conf
```

Look for the `devicetree` (or `fdt`) line. Buildroot's Zynq `extlinux.conf` says `devicetree /system.dtb`; the commands below assume `system.dtb`. If yours names another file, use that name everywhere.

**board** (back up the original once; the test stops a second run from overwriting the backup with a modified file):

```bash
[ -f /mnt/system.dtb.orig ] || cp /mnt/system.dtb /mnt/system.dtb.orig; ls -l /mnt
```

**laptop** (always start from the original):

```bash
cd ~/microzed-linux/practice/linux/05-platform-driver-dt && scp -O root@10.0.0.134:/mnt/system.dtb.orig board.dtb
```

**laptop**:

```bash
sh add-practice-node.sh board.dtb practice.dtb
```

**laptop**:

```bash
scp -O practice.dtb root@10.0.0.134:/mnt/system.dtb
```

**board** (`sync` and `umount` first: a FAT partition not cleanly unmounted can lose the file):

```bash
sync && umount /mnt && reboot
```

**board** (after the reboot: the node is there, and so is the device, still without a driver):

```bash
ls /proc/device-tree/practice/ && ls -l /sys/bus/platform/devices/practice
```

### The page's example (optional)

`example/example.c` is the driver for a pretend fan from the lesson page. Reading along on the page is enough. To run it, it needs its own node, `/fan`. `add-practice-node.sh` can't add that one, so add it by hand to `practice.dtb`, after running the script and before copying the file to the board. One reboot then gives you both nodes.

**laptop**:

```bash
fdtput -c practice.dtb /fan && fdtput -t s practice.dtb /fan compatible kit,fan && fdtput -t u practice.dtb /fan max-rpm 3000
```

**laptop**:

```bash
make push-example
```

**board** (after the reboot with that `.dtb`):

```bash
insmod /root/ex05/example/example.ko && dmesg | tail -n 1
```

It prints `kitfan fan: 3000 rpm, 2 pulses`. **board**:

```bash
rmmod example
```

### Put the original back

**board**:

```bash
mount /dev/mmcblk0p1 /mnt && cp /mnt/system.dtb.orig /mnt/system.dtb && sync && umount /mnt && reboot
```

If the board does not boot with a modified `.dtb`: put the SD card in the laptop, copy `system.dtb.orig` over `system.dtb` on the first (FAT) partition. `make flash` also restores everything (and removes the `.orig`).

## Build and run

**laptop**:

```bash
make push
```

### (a) Watch probe run

**board**:

```bash
insmod /root/ex05/dtpractice.ko && dmesg | tail -n 5
```

**board**:

```bash
ls /sys/bus/platform/drivers/dtpractice/ && ls -l /sys/bus/platform/devices/practice/driver
```

**board**:

```bash
cat /sys/bus/platform/devices/practice/greeting /sys/bus/platform/devices/practice/repeat
```

**board** (unbind and bind by hand: remove, then probe, without unloading the module):

```bash
echo practice > /sys/bus/platform/drivers/dtpractice/unbind && echo practice > /sys/bus/platform/drivers/dtpractice/bind && dmesg | tail -n 5
```

**board**:

```bash
rmmod dtpractice
```

### (b) Break `compatible` in the node: probe does not run

Every `.dtb` change below follows the same three steps: mount the boot partition on the board, copy from the laptop, unmount and reboot. Without the mount, `scp` writes into the empty `/mnt` folder of the root filesystem and the boot partition does not change.

**board**:

```bash
mount /dev/mmcblk0p1 /mnt
```

**laptop**:

```bash
COMPAT=fabio,wrong sh add-practice-node.sh board.dtb practice.dtb && scp -O practice.dtb root@10.0.0.134:/mnt/system.dtb
```

**board**:

```bash
sync && umount /mnt && reboot
```

**board**:

```bash
insmod /root/ex05/dtpractice.ko; dmesg | tail -n 3; ls /sys/bus/platform/drivers/dtpractice/
```

**board** (the device exists, without a driver; what the kernel compared):

```bash
ls /sys/bus/platform/devices/practice/ && cat /sys/bus/platform/devices/practice/of_node/compatible; echo
```

**board** (the override, step 1 of the matching: force this device onto this driver, whatever the compatible says):

```bash
echo dtpractice > /sys/bus/platform/devices/practice/driver_override && echo practice > /sys/bus/platform/drivers/dtpractice/bind && dmesg | tail -n 4
```

**board**:

```bash
rmmod dtpractice
```

### (c) `status = "disabled"`: no device at all

**board**:

```bash
mount /dev/mmcblk0p1 /mnt
```

**laptop**:

```bash
STATUS=disabled sh add-practice-node.sh board.dtb practice.dtb && scp -O practice.dtb root@10.0.0.134:/mnt/system.dtb
```

**board**:

```bash
sync && umount /mnt && reboot
```

**board** (the node is still in the tree, but no platform device was made from it):

```bash
cat /proc/device-tree/practice/status; echo; ls /sys/bus/platform/devices/ | grep practice
```

### (d) Mismatch from the driver side (no reboot)

Put the good node back first: mount on the board, then on the laptop `sh add-practice-node.sh board.dtb practice.dtb` and the same `scp`, then `sync && umount /mnt && reboot`. Then:

1. In `dtpractice.c`, change the table entry to `"fabio,practice-v2"`.
2. Rebuild and reload:

**laptop**:

```bash
make push
```

**board**:

```bash
rmmod dtpractice; insmod /root/ex05/dtpractice.ko; dmesg | tail -n 3
```

No probe line. Change it back, `make push`, reload: probe runs. This loop takes seconds; changing the `.dtb` takes a reboot. When you are unsure which side is wrong, change the driver side first.

When you are done, restore the original `.dtb` (above).

## Expected output

(a) `dmesg | tail` after `insmod` (timestamps differ):

```
[   95.112345] dtpractice practice: probe
[   95.112410] dtpractice practice: 1: Hello from the device tree
[   95.112440] dtpractice practice: 2: Hello from the device tree
[   95.112465] dtpractice practice: 3: Hello from the device tree
```

The first `insmod` after a boot also prints `loading out-of-tree module taints kernel`. That's harmless: it's there for every module that isn't part of the kernel.

`dev_info()` prefixes each line with the driver name and the device name.

```
# ls /sys/bus/platform/drivers/dtpractice/
bind      module    practice  uevent    unbind
# cat /sys/bus/platform/devices/practice/greeting /sys/bus/platform/devices/practice/repeat
Hello from the device tree
3
```

Unbind/bind prints `remove`, then the probe lines again.

(b) No `dtpractice` lines in `dmesg`; `ls /sys/bus/platform/drivers/dtpractice/` shows `bind module uevent unbind` (no `practice`); the device folder has no `driver` link; `of_node/compatible` prints `fabio,wrong`. After the `driver_override` + `bind`, the probe lines appear anyway.

(c) `status` prints `disabled`; `grep practice` prints nothing.

(d) Same as (b): silence.

With the **starter** (TODO 1 not done): (a) behaves like (b). After TODO 1 only: one `probe` line, and `greeting` reads `TODO`.

## Check yourself

1. In (b), the kernel printed nothing at all. Where could you look to find out that a node and a driver do not match? (Hint: `of_node/compatible` and `modinfo dtpractice.ko | grep alias`.)
2. Rename the driver (`.driver.name`) to `"practice"`, keep the broken `compatible` from (b), reload. What happens, and which step of `platform_match()` did it?
3. Remove the greeting from the node (`fdtput -d practice.dtb /practice practice,greeting` on the laptop after running the script). What does `dmesg` say, what is the return code, and does the `greeting` file exist?
4. Set `practice,repeat` to 1000. How many lines are logged, and why is the cap there?
5. Why does the driver not `kfree()` its `priv` in `remove()`? What would happen if it did?
6. Delete the `compatible` property instead of changing it (`fdtput -d ... compatible`). Is there still a platform device? (Read the "strict" check in `of_platform_bus_create()`.)

## Common mistakes

- **Driver name equal to the node name.** The platform bus falls back to "device name == driver name" (step 5). A driver called `practice` binds to the `/practice` node even with the wrong compatible, and (b) shows nothing. That is why this driver is `dtpractice`.
- **A typo in `compatible`.** No error anywhere: nothing matches, nothing happens. Compare `of_node/compatible` with the driver's table character by character.
- **Editing the wrong `.dtb`.** The file U-Boot loads is the one named in `extlinux.conf`. Editing `~/br-microzed/images/` changes nothing on the card until the next `make flash`.
- **Starting from the modified file.** Run the script on `system.dtb.orig` (or a copy of it), never on a file you already changed.
- **Rebooting without `sync; umount`.** FAT can lose the last write.
- **`.remove` returning int on 6.12.** Since 6.11 it returns void (the transition name `.remove_new` is going away). The `#if LINUX_VERSION_CODE` in the file keeps it building on older kernels too, as in your `dmaloop` driver.
- **`class_create(THIS_MODULE, name)`.** Not used here, but if you add a class: since 6.4 it takes only the name.
- **Service vs driver.** `dtpractice` has no process; it runs only in `probe`, `remove` and when sysfs files are read. Stop it with `rmmod` or `unbind`.
- **Looking for messages with `journalctl`.** BusyBox has none. Kernel messages: `dmesg`.

## Version notes

- `device_property_read_*()` works for device tree and ACPI. The older `of_property_read_*()` works only for device tree; both are fine on the Zynq.
- `.dev_groups` in `struct device_driver` (since 5.4): the core adds the files after a successful probe and removes them at unbind, so no `device_create_file()`/`device_remove_file()` pairs.
- `sysfs_emit()` (since 5.10) replaces `sprintf()` in show functions.
- `dev_err_probe()` (since 5.9) prints the error and returns it in one call; it stays quiet for `-EPROBE_DEFER`.

## Sources

- Platform devices and drivers: https://docs.kernel.org/driver-api/driver-model/platform.html
- Driver model, binding: https://docs.kernel.org/driver-api/driver-model/binding.html
- `platform_match()` in 6.12: https://elixir.bootlin.com/linux/v6.12/source/drivers/base/platform.c
- `struct platform_driver` in 6.12: https://elixir.bootlin.com/linux/v6.12/source/include/linux/platform_device.h
- Device creation from the tree (`of_platform_populate`, status check): https://elixir.bootlin.com/linux/v6.12/source/drivers/of/platform.c
- Device tree usage: https://docs.kernel.org/devicetree/usage-model.html
- Unified device property API: https://elixir.bootlin.com/linux/v6.12/source/include/linux/property.h
- Bootlin "Linux kernel and driver development" (device tree, platform drivers, the driver model): https://bootlin.com/training/kernel/
