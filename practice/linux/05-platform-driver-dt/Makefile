# Exercise 05: platform driver matched by a device tree node.
#
#   make                 build dtpractice.ko (your version) against the Buildroot kernel
#   make solution        build solution/dtpractice.ko (the model solution)
#   make push            build, then copy dtpractice.ko to the board (/root/ex05/)
#   make push-solution   same with solution/dtpractice.ko
#   make clean
#
# The device tree node is added separately with add-practice-node.sh
# (README, "Put the node on the board").

ifneq ($(KERNELRELEASE),)

obj-m := dtpractice.o

else

BR    ?= $(HOME)/br-microzed
# The kernel source tree Buildroot built (build/linux-<version> or build/linux-custom)
KDIR  ?= $(shell ls -d $(BR)/build/linux-* 2>/dev/null | grep -v -e headers -e firmware | head -n1)
CROSS ?= $(BR)/host/bin/arm-linux-
BOARD ?= 10.0.0.134

KMAKE  = $(MAKE) -C $(KDIR) ARCH=arm CROSS_COMPILE=$(CROSS)

all:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR) modules

solution:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) M=$(CURDIR)/solution modules

push: all
	ssh root@$(BOARD) mkdir -p /root/ex05
	scp -O dtpractice.ko root@$(BOARD):/root/ex05/

push-solution: solution
	ssh root@$(BOARD) mkdir -p /root/ex05
	scp -O solution/dtpractice.ko root@$(BOARD):/root/ex05/

clean:
	for d in . solution; do \
	  rm -f $$d/*.o $$d/*.ko $$d/*.mod $$d/*.mod.c $$d/.*.cmd $$d/modules.order $$d/Module.symvers; \
	done

.PHONY: all solution push push-solution clean

endif
