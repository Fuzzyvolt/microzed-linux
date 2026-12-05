#!/bin/sh
# Laptop only: build a fake /sys/bus/iio/devices tree, to test xadc_read
# without the board ("make native" reads it).
#
# It has two devices, in the order that catches the classic mistake:
#   iio:device0  name "adcsim"   (like the adciio driver)
#   iio:device1  name "xadc"     (values like a real Zynq-7010)
#
# Usage: sh make-fake-iio.sh [folder]     (default: ./fake-iio)
set -e

DIR=${1:-fake-iio}

rm -rf "$DIR"
mkdir -p "$DIR/iio:device0" "$DIR/iio:device1"

echo adcsim > "$DIR/iio:device0/name"
echo 0      > "$DIR/iio:device0/in_voltage0_raw"

X="$DIR/iio:device1"
echo xadc          > "$X/name"
# Temperature: scale = 503975 / 2^12, offset = -(273150 * 2^12 / 503975),
# the values the XADC driver reports for a 12-bit Zynq XADC.
echo 2600          > "$X/in_temp0_raw"
echo -2219         > "$X/in_temp0_offset"
echo 123.040771484 > "$X/in_temp0_scale"
# VCCINT: scale = 3000 mV / 2^12
echo 1367          > "$X/in_voltage0_vccint_raw"
echo 0.732421875   > "$X/in_voltage0_vccint_scale"
echo vccint        > "$X/in_voltage0_vccint_label"

echo "Fake IIO tree in $DIR. Expected from xadc_read: 46.9 C, 1.001 V"
