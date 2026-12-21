# Exercise 04: misc character driver /dev/practice (out-of-tree module).
#
#   make                 build practice.ko (your version) against the Buildroot kernel
#   make solution        build solution/practice.ko (the model solution)
#   make push            build, then copy practice.ko and test.sh to the board (/root/ex04/)
#   make push-solution   same with solution/practice.ko
#   make native          laptop: build your version for the laptop's own kernel
#   make native-solution laptop: same with the solution
#   make example         build example/example.ko (the lesson's example)
#   make push-example    same, then copy the example folder to the board (/root/ex04/example/)
#   make clean
#
# The kernel build system (Kbuild) reads this file twice: once from here
# (KERNELRELEASE empty), and again from inside the kernel tree, where only
# the obj-m line matters. The solution is a separate folder with its own
# Makefile because Kbuild builds one folder at a time.

ifneq ($(KERNELRELEASE),)

obj-m := practice.o

else

BR    ?= $(HOME)/br-microzed
# The kernel source tree Buildroot built (build/linux-<version> or build/linux-custom)
KDIR  ?= $(shell ls -d $(BR)/build/linux-* 2>/dev/null | grep -v -e headers -e firmware | head -n1)
CROSS ?= $(BR)/host/bin/arm-linux-
BOARD ?= 10.0.0.134

KMAKE  = $(MAKE) -C $(KDIR) ARCH=arm CROSS_COMPILE=$(CROSS)
NATIVE_KDIR = /lib/modules/$(shell uname -r)/build

all:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR) modules

solution:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR)/solution modules

push: all
	ssh root@$(BOARD) mkdir -p /root/ex04
	scp -O practice.ko test.sh root@$(BOARD):/root/ex04/

push-solution: solution
	ssh root@$(BOARD) mkdir -p /root/ex04
	scp -O solution/practice.ko test.sh root@$(BOARD):/root/ex04/

native:
	$(MAKE) -C $(NATIVE_KDIR) M=$(CURDIR) modules

native-solution:
	$(MAKE) -C $(NATIVE_KDIR) M=$(CURDIR)/solution modules

example:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR)/example modules

push-example: example
	ssh root@$(BOARD) mkdir -p /root/ex04/example
	scp -O example/example.ko $(wildcard example/*.sh) root@$(BOARD):/root/ex04/example/

clean:
	for d in . solution example; do \
	  rm -f $$d/*.o $$d/*.ko $$d/*.mod $$d/*.mod.c $$d/.*.cmd $$d/modules.order $$d/Module.symvers; \
	done

.PHONY: all example push-example solution push push-solution native native-solution clean

endif
