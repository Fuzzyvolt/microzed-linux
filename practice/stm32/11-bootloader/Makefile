# Project 11: a bootloader and the app it starts. Two programs, two slots.
#
#   make                 build the bootloader (your exercise.c) and both app images
#   make test            laptop tests: the image wrapping and your boot_check_slot()
#   make flash           write the bootloader, app 1.0.0 to slot A, app 1.1.0 to slot B
#   make flash-bad       write a corrupted app 1.2.0 to slot B (after make flash)
#   make erase-slots     erase both slots: the bootloader has nothing to start
#   make solution, make test-solution, make flash-solution: the same with solution.c
#   make openocd, make gdb, make diff, make clean: as in every project
#
# The bootloader uses common/stm32.mk's rules, with its own linker script.
# The apps and the laptop tools have their own rules below.

KATA08 := ../../c-katas/08-fw-image-check

GIVEN_SRCS  = boot/main.c $(KATA08)/crc32_given.c
COMMON_SRCS = leds.c tick.c uart.c
include ../common/stm32.mk

# Kata 08's fw_image.h and CRC-32: the same image format on both sides.
CPPFLAGS += -I$(KATA08)
# The bootloader gets sector 0 only (boot/boot.ld), not all of flash.
LDFLAGS_ALL_FLASH := $(LDFLAGS)
LDFLAGS := $(subst $(COMMON)/stm32h735.ld,boot/boot.ld,$(LDFLAGS_ALL_FLASH))

# ---- the app, built once per slot -----------------------------------------
# Versions: (major << 16) | (minor << 8) | patch.
SLOT_A_ADDR := 0x08020000
SLOT_B_ADDR := 0x08080000
VERSION_a   := 0x00010000
VERSION_b   := 0x00010100
VERSION_bad := 0x00010200

OBJCOPY  := arm-none-eabi-objcopy
APP_SRCS := app/main.c app/system_app.c $(COMMON)/startup.c \
            $(COMMON)/leds.c $(COMMON)/tick.c $(COMMON)/uart.c
APP_LDFLAGS = $(subst $(COMMON)/stm32h735.ld,app/slot_$*.ld,$(LDFLAGS_ALL_FLASH))

build/app_%.elf: $(APP_SRCS) app/slot_%.ld sections.ld bootloader.h | check-vendor
	@mkdir -p build
	$(CC) $(CPU) $(CFLAGS) $(CPPFLAGS) -DAPP_SLOT_ADDR=$(SLOT_$(call upper,$*)_ADDR)u \
		-DAPP_VERSION=$(VERSION_$*)u $(APP_LDFLAGS) -Wl,-Map=build/app_$*.map -o $@ $(APP_SRCS)

# Flash contents only, from the vector table on: what goes after the 1 KB header.
build/app_%.bin: build/app_%.elf
	$(OBJCOPY) -O binary $< $@

build/slot_a.bin: build/app_a.bin build/mkimage
	build/mkimage $(VERSION_a) $< $@
build/slot_b.bin: build/app_b.bin build/mkimage
	build/mkimage $(VERSION_b) $< $@
# A newer version, linked for slot B, then damaged after its CRC was computed.
build/slot_b_bad.bin: build/app_b.bin build/mkimage
	build/mkimage --corrupt $(VERSION_bad) $< $@

upper = $(subst a,A,$(subst b,B,$(1)))

# Keep the .elf and .bin files (gdb and objdump want them).
.SECONDARY: build/app_a.elf build/app_b.elf build/app_a.bin build/app_b.bin

IMAGES := build/slot_a.bin build/slot_b.bin build/slot_b_bad.bin

# "make" and "make solution" build the images too.
exercise solution: $(IMAGES)

# ---- on the laptop: mkimage and the tests ---------------------------------
HOSTCC     ?= gcc
HOSTCFLAGS ?= -std=c11 -Wall -Wextra -Wconversion -g -O1
HOST_CPPFLAGS := -I. -Ihost -I$(KATA08) -I../../c-katas/common
UNAME := $(shell uname -s)
ifeq ($(UNAME),Linux)
SAN ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
RUN ?= setarch $(shell uname -m) -R
endif

build/mkimage: host/mkimage.c host/wrap.c host/wrap.h bootloader.h $(KATA08)/crc32_given.c
	@mkdir -p build
	$(HOSTCC) $(HOSTCFLAGS) $(HOST_CPPFLAGS) -o $@ host/mkimage.c host/wrap.c $(KATA08)/crc32_given.c

HOST_TEST_SRCS = host/test.c host/wrap.c $(KATA08)/crc32_given.c

.PHONY: test test-solution flash-bad erase-slots

test:
	@mkdir -p build
	$(HOSTCC) $(HOSTCFLAGS) $(SAN) $(HOST_CPPFLAGS) -DHOST_TEST -o build/test_exercise \
		$(HOST_TEST_SRCS) exercise.c
	$(RUN) build/test_exercise

test-solution:
	@mkdir -p build
	$(HOSTCC) $(HOSTCFLAGS) $(SAN) $(HOST_CPPFLAGS) -DHOST_TEST -o build/test_solution \
		$(HOST_TEST_SRCS) solution.c
	$(RUN) build/test_solution

# ---- flashing -----------------------------------------------------------------
# common/stm32.mk's flash rule writes build/exercise.elf (the bootloader).
# These extra OpenOCD commands write the two slot images first.
flash flash-solution: OPENOCD_ARGS += \
	-c "program build/slot_a.bin $(SLOT_A_ADDR) verify" \
	-c "program build/slot_b.bin $(SLOT_B_ADDR) verify"

flash-bad: build/slot_b_bad.bin
	$(OPENOCD) $(OPENOCD_ARGS) -c "program build/slot_b_bad.bin $(SLOT_B_ADDR) verify reset exit"

# Slots A and B are sectors 1 to 6: 6 x 128 KB from 0x08020000.
erase-slots:
	$(OPENOCD) $(OPENOCD_ARGS) -c "init" -c "reset init" \
		-c "flash erase_address $(SLOT_A_ADDR) 0xC0000" -c "reset run" -c "shutdown"

# make gdb: the bootloader's symbols (common/stm32.mk) plus both apps', so
# "break main" stops in the bootloader, then again in the app.
gdb: GDB += -ex "set confirm off" -ex "add-symbol-file build/app_a.elf" \
	-ex "add-symbol-file build/app_b.elf"
