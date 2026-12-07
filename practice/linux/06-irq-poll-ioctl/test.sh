#!/bin/sh
# test.sh - exercise /dev/pbutton on the board.
# Run it from the folder that holds pbutton.ko and pbtest:
#     sh /root/ex06/test.sh
# Without the button steps (selftest only):
#     NOPRESS=1 sh /root/ex06/test.sh
#
# It stops myled_irq (it owns PB1, GPIO line 51) and starts it again at
# the end. Compare the output with the "Expected output" section of README.md.

cd "$(dirname "$0")" || exit 1
DEV=/dev/pbutton
MYLED_WAS_LOADED=0
FAILED=0

step() {
	echo
	echo "=== $1"
}

finish() {
	if [ $MYLED_WAS_LOADED = 1 ]; then
		step "give PB1 back to myled_irq"
		/etc/init.d/S30myled start
	fi
}
trap finish EXIT
trap 'exit 130' INT TERM

step "0. free PB1 (myled_irq owns GPIO line 51)"
if grep -q "^myled_irq " /proc/modules; then
	MYLED_WAS_LOADED=1
	/etc/init.d/S30myled stop
else
	echo "myled_irq not loaded"
fi

step "1. load the module"
if grep -q "^pbutton " /proc/modules; then
	echo "(already loaded: unloading the old one first)"
	rmmod pbutton
fi
if ! insmod ./pbutton.ko; then
	echo "insmod failed, see dmesg"
	exit 1
fi
if [ ! -e $DEV ]; then
	echo "$DEV missing: the driver loaded but did not bind."
	if [ -d /proc/device-tree/practice-button ]; then
		echo "The node is there. Check dmesg for a probe error:"
		dmesg | grep -i pbutton | tail -n 5
	else
		echo "No /proc/device-tree/practice-button: put the node on the board (README)."
	fi
	rmmod pbutton
	exit 1
fi
ls -l $DEV
grep pbutton /proc/interrupts

step "2. checks without pressing (do not touch PB1)"
./pbtest selftest || FAILED=1

if [ "${NOPRESS:-0}" = 1 ]; then
	echo
	echo "(NOPRESS=1: button steps skipped)"
else
	step "3. press PB1 3 times: poll(), read(), event timestamps"
	./pbtest reset >/dev/null
	./pbtest wait 3 30 || FAILED=1

	step "4. counters (edges > presses = bounce and releases)"
	./pbtest info
	grep pbutton /proc/interrupts

	step "5. debounce 0 ms: press PB1 5 times, slowly"
	./pbtest debounce 0
	./pbtest reset
	./pbtest wait 5 30
	./pbtest info
	./pbtest debounce 20
fi

step "6. kernel messages"
dmesg | grep pbutton | tail -n 8

step "7. unload"
rmmod pbutton
if [ -e $DEV ]; then
	echo "$DEV still exists?"
else
	echo "$DEV is gone"
fi

echo
if [ $FAILED = 0 ]; then
	echo "test.sh: all checks passed"
else
	echo "test.sh: some checks FAILED (see above)"
fi
