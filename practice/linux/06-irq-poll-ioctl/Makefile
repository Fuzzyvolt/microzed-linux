# Exercise 06: button interrupt, event queue, blocking read, poll, ioctl.
#
#   make                 build pbutton.ko (your version) and pbtest, for the board
#   make solution        build solution/pbutton.ko (the model solution) and pbtest
#   make push            build, then copy pbutton.ko, pbtest and test.sh to the board (/root/ex06/)
#   make push-solution   same with solution/pbutton.ko
#   make native          laptop: compile check only, against the laptop's kernel
#                        headers (the driver cannot bind there: no PB1), and
#                        pbtest with gcc
#   make example         build example/example.ko (the lesson's example)
#   make push-example    same, then copy the example folder to the board (/root/ex06/example/)
#   make clean
#
# The device tree node is added separately with add-button-node.sh
# (README, "Put the node on the board").
#
# pbtest.c is a user program: built with the Buildroot cross compiler, like
# exercises 01 and 02. Use PBCC=gcc to build it for the laptop. (Not CC=:
# a CC on the command line would also reach the kernel build.)

ifneq ($(KERNELRELEASE),)

obj-m := pbutton.o

else

BR    ?= $(HOME)/br-microzed
# The kernel source tree Buildroot built (build/linux-<version> or build/linux-custom)
KDIR  ?= $(shell ls -d $(BR)/build/linux-* 2>/dev/null | grep -v -e headers -e firmware | head -n1)
CROSS ?= $(BR)/host/bin/arm-linux-
BOARD ?= 10.0.0.134
PBCC  ?= $(CROSS)gcc
PBCFLAGS ?= -Wall -Wextra -O2

KMAKE  = $(MAKE) -C $(KDIR) ARCH=arm CROSS_COMPILE=$(CROSS)
NATIVE_KDIR = /lib/modules/$(shell uname -r)/build

all: module pbtest

module:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR) modules

solution: module-solution pbtest

module-solution:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR)/solution modules

pbtest: pbtest.c pbutton.h
	$(PBCC) $(PBCFLAGS) -o $@ pbtest.c

push: all
	ssh root@$(BOARD) mkdir -p /root/ex06
	scp -O pbutton.ko pbtest test.sh root@$(BOARD):/root/ex06/

push-solution: solution
	ssh root@$(BOARD) mkdir -p /root/ex06
	scp -O solution/pbutton.ko pbtest test.sh root@$(BOARD):/root/ex06/

native:
	$(MAKE) -C $(NATIVE_KDIR) M=$(CURDIR) modules
	$(MAKE) -C $(NATIVE_KDIR) M=$(CURDIR)/solution modules
	gcc $(PBCFLAGS) -o pbtest_native pbtest.c

example:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR)/example modules

push-example: example
	ssh root@$(BOARD) mkdir -p /root/ex06/example
	scp -O example/example.ko $(wildcard example/*.sh) root@$(BOARD):/root/ex06/example/

clean:
	for d in . solution example; do \
	  rm -f $$d/*.o $$d/.module-common.o $$d/*.ko $$d/*.mod $$d/*.mod.c $$d/.*.cmd $$d/modules.order $$d/Module.symvers; \
	done
	rm -f pbtest pbtest_native

.PHONY: all example push-example module solution module-solution push push-solution native clean

endif
