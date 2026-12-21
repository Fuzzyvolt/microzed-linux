# Shared rules for every STM32 project. Each project's Makefile sets:
#   GIVEN_SRCS    the project's own given files (main.c, ...)
#   COMMON_SRCS   which common/*.c to link, besides startup.c and system.c
# and then includes this file.
#
#   make                 build your exercise.c       -> build/exercise.elf
#   make solution        build the model solution.c  -> build/solution.elf
#   make flash           build and write your version to the board, then run it
#   make flash-solution  the same with the model solution
#   make openocd         start the debug server (leave it running, use a second terminal)
#   make gdb             connect gdb to it, load your version, stop at main()
#   make diff            your exercise.c next to solution.c
#   make example         run the lesson's example.c on the laptop, with a pretend chip (example.h)
#   make clean

STM32  := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
COMMON := $(STM32)/common
VENDOR := $(STM32)/vendor

CC      := arm-none-eabi-gcc
SIZE    := arm-none-eabi-size
GDB     ?= gdb-multiarch
OPENOCD ?= openocd
# "set OCTOSPI1 0": don't set up the external Octo-SPI flash, which no project uses.
OPENOCD_ARGS ?= -c "set OCTOSPI1 0" -f board/stm32h735g-disco.cfg

# Cortex-M7 with the double-precision FPU (fpv5-d16), floats passed in FPU registers.
CPU := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard

CFLAGS ?= -std=c11 -Wall -Wextra -Wconversion -g3 -O1
CFLAGS += -ffunction-sections -fdata-sections
# -isystem for ST's and ARM's headers: their own -Wconversion warnings are hidden,
# so every warning you see is about your code.
CPPFLAGS := -DSTM32H735xx -I. -I$(COMMON) \
            -isystem $(VENDOR)/cmsis_device_h7/Include -isystem $(VENDOR)/cmsis_core/Include

# -nostartfiles: our startup.c instead of the toolchain's.
# nano.specs: the small C library (for memcpy and friends). nosys.specs: no OS underneath.
# --gc-sections: drop functions nothing calls. --print-memory-usage: the FLASH/DTCM summary.
LDFLAGS := -T$(COMMON)/stm32h735.ld -nostartfiles --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections -Wl,--print-memory-usage

ALL_SRCS = $(GIVEN_SRCS) $(COMMON)/startup.c $(COMMON)/system.c $(addprefix $(COMMON)/,$(COMMON_SRCS))

.PHONY: example exercise solution flash flash-solution openocd gdb diff clean check-vendor

exercise: check-vendor
	@mkdir -p build
	$(CC) $(CPU) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -Wl,-Map=build/exercise.map \
		-o build/exercise.elf exercise.c $(ALL_SRCS)
	$(SIZE) build/exercise.elf

solution: check-vendor
	@mkdir -p build
	$(CC) $(CPU) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -Wl,-Map=build/solution.map \
		-o build/solution.elf solution.c $(ALL_SRCS)
	$(SIZE) build/solution.elf

flash: exercise
	$(OPENOCD) $(OPENOCD_ARGS) -c "program build/exercise.elf verify reset exit"

flash-solution: solution
	$(OPENOCD) $(OPENOCD_ARGS) -c "program build/solution.elf verify reset exit"

openocd:
	$(OPENOCD) $(OPENOCD_ARGS)

gdb: exercise
	$(GDB) -q build/exercise.elf \
		-ex "target extended-remote localhost:3333" \
		-ex "load" \
		-ex "monitor reset halt" \
		-ex "break main" \
		-ex "continue"

# Plain gcc for the laptop: example.h stands in for the chip's registers.
example:
	@mkdir -p build
	@gcc -std=c11 -Wall -Wextra -g -O0 -o build/example example.c
	@./build/example

diff:
	-diff -u exercise.c solution.c

clean:
	rm -rf build

check-vendor:
	@if [ ! -f "$(VENDOR)/cmsis_device_h7/Include/stm32h735xx.h" ] || \
	    [ ! -f "$(VENDOR)/cmsis_core/Include/core_cm7.h" ]; then \
		echo "ST's register headers are missing. Run this once, in practice/stm32:"; \
		echo "    make vendor"; \
		exit 1; \
	fi
