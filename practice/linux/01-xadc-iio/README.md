# 01: Read the XADC through IIO sysfs

**Start here:** [`visual/sysfs.html`](../../visual/sysfs.html). One page with the picture, an example program explained line by line, practice questions, and hints for writing it yourself. Open it in a browser, on the laptop or the phone.

Write a C program that finds the XADC in `/sys/bus/iio/devices/`, then prints the die temperature in °C and VCCINT in volts.

What was tested: the laptop build (`make native`) against the fake tree from `make-fake-iio.sh`: the solution prints 46.9 °C and 1.001 V, the starter exits with "no IIO device". The starter, the solution and the example were also built for 32-bit ARM (Ubuntu's gcc 13.3) and run on an emulated Zynq board (QEMU, Linux 6.8) with the real XADC driver. The solution finds the XADC there, also when another device takes number 0, but the emulated sensor always gives 0. **Not tested:** Buildroot's compiler, and the real board.

## Concept

The kernel has a framework for ADCs and sensors called IIO (Industrial I/O). A driver describes its channels; the IIO core makes one folder per device and one small text file per value. Reading a file makes the kernel read the hardware right then.

```
 xadc_read (user space)
    |  fopen + fgets "/sys/bus/iio/devices/iio:device1/in_temp0_raw"
    v
 read() system call --> VFS --> sysfs
    |                            (the file exists only in RAM; its
    v                             content is made when you read it)
 IIO core  --> xadc driver: read_raw(channel = temp0, RAW)
    |                --> XADC register (12-bit result)
    v
 "2600\n"  back to your buffer
```

One folder per IIO device. The number in `iio:deviceN` is the order the drivers registered, not a fixed address. The `name` file tells you which device it is:

```
/sys/bus/iio/devices/
  iio:device0/name        "adcsim"   (only if the adciio driver is loaded)
  iio:device1/name        "xadc"
              in_temp0_raw, in_temp0_offset, in_temp0_scale
              in_voltage0_vccint_raw, in_voltage0_vccint_scale, in_voltage0_vccint_label
              in_voltage1_vccaux_raw, ...
```

The IIO rule from the kernel ABI document: **value = (raw + offset) × scale**. A channel with no `_offset` file has offset 0. Units after the rule:
- temperature: milli degrees Celsius
- voltage: millivolts

Where the numbers come from, for the 12-bit Zynq XADC (from the driver source, `drivers/iio/adc/xilinx-xadc-core.c`):
- `in_temp0_scale` = 503975 / 2^12 = 123.040771484
- `in_temp0_offset` = -(273150 × 2^12 / 503975) = -2219 (integer)
- `in_voltage0_vccint_scale` = 3000 / 2^12 = 0.732421875 (3 V full scale for the supply channels)

Example: raw 2600 → (2600 - 2219) × 123.04 = 46879 m°C = 46.9 °C.

File names checked against the 6.12 source: the temperature channel is `IIO_TEMP`, index 0, with RAW, SCALE and OFFSET "separate" (its own files). Voltage channels are `IIO_VOLTAGE` with an `extend_name` ("vccint", "vccaux", ...), so the name is in the file name: `in_voltage0_vccint_raw`. They have RAW and SCALE but no OFFSET. Your board also has `in_voltage0_vccint_label` (your status CGI reads it); this program does not need it.

## What to write

Start from `xadc_read.c`. The TODOs, in order:
1. `read_number()`: convert the text with `strtod()` and detect "not a number".
2. `find_iio_device()`: `opendir`/`readdir`, read each `<entry>/name`, keep the one equal to `"xadc"`.
3. `print_temperature()`: read the three files, apply the rule, print °C.
4. `print_vccint()`: read raw and scale, print V.

The model solution is `solution.c`.

## Build and run

**laptop** (build, copy to `/root/ex01/` on the board):

```bash
cd ~/microzed-linux/practice/linux/01-xadc-iio && make push
```

**board**:

```bash
/root/ex01/xadc_read
```

The model solution, when you want to compare behaviour:

**laptop**:

```bash
make push-solution
```

**board**:

```bash
/root/ex01/xadc_read_solution
```

Optional, test on the laptop without the board (native gcc, fake sysfs tree):

**laptop**:

```bash
sh make-fake-iio.sh && make native && ./xadc_read_native
```

The fake tree puts `adcsim` at `iio:device0` and `xadc` at `iio:device1`, so a program that assumes `iio:device0` fails there.

Check your result against the shell (same rule, with awk, like your status CGI):

**board**:

```bash
cd /sys/bus/iio/devices && grep -l xadc */name
```

**board** (use the folder the line above printed):

```bash
cd /sys/bus/iio/devices/iio:device0 && cat in_temp0_raw in_temp0_offset in_temp0_scale
```

## Expected output

Values change with the board's temperature and supply. The shape:

```
XADC found at:   /sys/bus/iio/devices/iio:device0
Die temperature: 46.9 C   (raw 2600, offset -2219, scale 123.040771484)
VCCINT:          1.001 V   (raw 1367, scale 0.732421875)
```

- The temperature should be between about 35 and 60 °C on a bench, and rise if you put a finger on the Zynq.
- VCCINT is the PL core supply, nominally 1.0 V.
- With `adciio` loaded (`ADC_DRIVER=adciio /etc/init.d/S40pl start`), the folder can be `iio:device1`. The program must still find it.

## Check yourself

1. Load the adciio driver so that `adcsim` exists, then run your program. Does it still find the XADC? What does `ls /sys/bus/iio/devices/` show?
2. Why is the offset added *before* the scale is applied? Compute 2600 × 123.04 - 2219 and compare.
3. `in_temp0_scale` is not an integer. What would `atoi()` return for it, and what temperature would you print?
4. Read `in_temp0_raw` twice in a row from the shell (`cat` twice). Are the values the same? Why can a sysfs file give a different value each time it is opened?
5. Your program reads raw, then offset, then scale, with three `open()` calls. Could the raw value and the others come from different moments? Does it matter here (which ones can change)?
6. There is no `in_temp0_input` file. What would it hold if the driver provided it?

## Common mistakes

- **Assuming `iio:device0`.** The number is the registration order. Your status CGI loops over `iio:device*` and checks `name` for this reason. Do the same in C.
- **Comparing `"xadc\n"` with `"xadc"`.** sysfs values end with a newline; `fgets()` keeps it. Strip it before `strcmp()`.
- **Scale applied in the wrong order or wrong unit.** The rule is (raw + offset) × scale, and the result is in milli-units (m°C, mV). Divide by 1000 for °C and V.
- **Parsing with `atoi()` or `%d`.** Scales are decimals. Use `strtod()` (or `%lf`).
- **Forgetting `closedir()` / `fclose()`** on an error path. Each function above has one way in and closes what it opened before every return.
- **Writing to sysfs files without need.** Some IIO files are writable (for example `sampling_frequency`). This program only reads.
- **`dmesg` vs this program's output.** This program prints to stdout. `dmesg` shows kernel messages only (the XADC driver's own messages at boot). BusyBox has no `journalctl`.

## Version notes

- The XADC file names come from the channel table in the driver; mainline and linux-xlnx 6.12 use the same `extend_name` scheme. The ABI document dates the channel `_label` files to kernel 5.8; your 6.12 board has them (the status CGI reads them).
- On UltraScale+ parts the same driver calls the device `xilinx-system-monitor`, not `xadc`, and uses different scale and offset values. The search by name handles that if you change `WANTED_NAME`.

## Sources

- Kernel IIO sysfs ABI (raw, offset, scale, units, `name`, `_label`): https://www.kernel.org/doc/Documentation/ABI/testing/sysfs-bus-iio
- XADC driver, channel tables and scale/offset code: https://github.com/Xilinx/linux-xlnx/blob/xlnx_rebase_v6.12_LTS/drivers/iio/adc/xilinx-xadc-core.c (mainline: https://elixir.bootlin.com/linux/v6.12/source/drivers/iio/adc/xilinx-xadc-core.c)
- Kernel IIO overview: https://docs.kernel.org/driver-api/iio/intro.html
- Bootlin "Embedded Linux system development" (sysfs, cross-compiling user programs): https://bootlin.com/training/embedded-linux/
