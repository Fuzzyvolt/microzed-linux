#!/bin/sh
# Laptop only, optional: make a simulated GPIO chip with the kernel's
# gpio-sim module, so the GPIO programs can run without the board.
#
#   sudo sh gpio-sim.sh up      create a chip with 2 lines: 0 = "led", 1 = "button"
#   sudo sh gpio-sim.sh down    remove it
#
# Check first that your kernel has the module (no output = not available):
#   grep GPIO_SIM /boot/config-$(uname -r)
#
# How it works (kernel doc admin-guide/gpio/gpio-sim): you describe the chip
# by making folders and writing files in configfs, then write 1 to "live".
# The kernel then creates a real /dev/gpiochipN. For each line it adds a
# sysfs folder sim_gpioN with "pull" (drive an input) and "value" (read an
# output).
set -e

CONFIGFS=/sys/kernel/config
DEV=$CONFIGFS/gpio-sim/practice-sim
BANK=$DEV/gpio-bank0

up() {
	modprobe gpio-sim
	# configfs is normally mounted already (systemd does it on Mint).
	if [ ! -d $CONFIGFS/gpio-sim ]; then
		mount -t configfs none $CONFIGFS
	fi

	mkdir $DEV
	mkdir $BANK
	echo 2 > $BANK/num_lines
	# Line folders must be called line<offset>.
	mkdir $BANK/line0
	echo led > $BANK/line0/name
	mkdir $BANK/line1
	echo button > $BANK/line1/name

	echo 1 > $DEV/live

	CHIP=$(cat $BANK/chip_name)
	PDEV=$(cat $DEV/dev_name)
	SIM=/sys/devices/platform/$PDEV/$CHIP
	echo "Simulated chip: $CHIP (/dev/$CHIP), platform device $PDEV"
	echo "Press the button:    echo pull-up   > $SIM/sim_gpio1/pull"
	echo "Release the button:  echo pull-down > $SIM/sim_gpio1/pull"
	echo "Read the LED:        cat $SIM/sim_gpio0/value"
}

down() {
	echo 0 > $DEV/live
	rmdir $BANK/line0 $BANK/line1
	rmdir $BANK
	rmdir $DEV
	echo "Removed"
}

case "$1" in
	up)
		up
		;;
	down)
		down
		;;
	*)
		echo "usage: sudo sh $0 up|down"
		exit 1
		;;
esac
