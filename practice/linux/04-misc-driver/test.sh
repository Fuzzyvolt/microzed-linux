#!/bin/sh
# test.sh - exercise /dev/practice on the board.
# Run it from the folder that holds practice.ko:  sh /root/ex04/test.sh
#
# Some steps are SUPPOSED to fail (the 100-byte write). Compare with the
# "Expected output" section of README.md.

cd "$(dirname "$0")" || exit 1
DEV=/dev/practice

step() {
	echo
	echo "=== $1"
}

step "1. load the module"
if grep -q "^practice " /proc/modules; then
	echo "(already loaded: unloading the old one first)"
	rmmod practice
fi
if ! insmod ./practice.ko; then
	echo "insmod failed, see dmesg"
	exit 1
fi
ls -l $DEV

step "2. write with echo, read back with cat"
echo "hello practice driver" > $DEV
cat $DEV

step "3. read 4 bytes per read() with dd (tests *ppos; count=20 stops a driver that never returns 0)"
dd if=$DEV bs=4 count=20

step "4. write exactly 64 bytes in one write() (fits)"
dd if=/dev/zero of=$DEV bs=64 count=1
echo "bytes stored: $(wc -c < $DEV)"

step "5. write 100 bytes in one write() (too big: expect 'No space left on device')"
dd if=/dev/zero of=$DEV bs=100 count=1
echo "dd exit status: $? (not 0 = refused)"
echo "bytes stored: $(wc -c < $DEV) (unchanged: a refused write stores nothing)"

step "6. seven 10-byte writes on one open file (the 7th does not fit)"
dd if=/dev/zero of=$DEV bs=10 count=7
echo "bytes stored: $(wc -c < $DEV)"

step "7. kernel messages"
dmesg | tail -n 8

step "8. unload"
rmmod practice
if [ -e $DEV ]; then
	echo "$DEV still exists?"
else
	echo "$DEV is gone"
fi
