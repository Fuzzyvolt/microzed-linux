# Model solution of exercise 06, built on its own:
#   make        build pbutton.ko here, against the Buildroot kernel
#   make clean
# Usually you run "make solution" / "make push-solution" in the folder above.

ifneq ($(KERNELRELEASE),)

obj-m := pbutton.o
# pbutton.h is one folder up, shared with the starter and pbtest.c.
ccflags-y := -I$(src)/..

else

BR    ?= $(HOME)/br-microzed
KDIR  ?= $(shell ls -d $(BR)/build/linux-* 2>/dev/null | grep -v -e headers -e firmware | head -n1)
CROSS ?= $(BR)/host/bin/arm-linux-

KMAKE  = $(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=arm CROSS_COMPILE=$(CROSS)

all:
	@test -n "$(KDIR)" || { echo "Kernel tree not found in $(BR)/build/"; exit 1; }
	$(KMAKE) modules

clean:
	rm -f *.o *.ko *.mod *.mod.c .*.cmd modules.order Module.symvers

.PHONY: all clean

endif
