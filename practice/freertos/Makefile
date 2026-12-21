# Makefile for the FreeRTOS practice kit (POSIX/Linux simulator port).
#
# Usage (run in practice/freertos/):
#
#   make EX=01-tasks                build your starter: 01-tasks/exercise.c
#   make EX=01-tasks SOLUTION=1     build the model answer: 01-tasks/solution.c
#   make EX=01-tasks run            build, then run it (stop with Ctrl-C)
#   make EX=01-tasks example        build and run the lesson's 01-tasks/example.c for 3 seconds
#   make clean                      delete the build/ folder
#
# The program ends up in build/, named after the exercise:
#   build/01-tasks            (from exercise.c)
#   build/01-tasks-solution   (from solution.c)
#
# Every build compiles the FreeRTOS kernel files too. That takes a few
# seconds but keeps this Makefile short and easy to read.

# Where the FreeRTOS-Kernel clone is (see README.md, "Setup").
# Override it on the command line if you put it somewhere else:
#   make EX=01-tasks FREERTOS_KERNEL=/path/to/FreeRTOS-Kernel
FREERTOS_KERNEL ?= $(HOME)/FreeRTOS-Kernel

# Which exercise to build, and whether to build the starter or the solution.
EX       ?= 01-tasks
SOLUTION ?= 0
EXAMPLE  ?= 0

# ---------------------------------------------------------------------------
# Pick the application source file
# ---------------------------------------------------------------------------

ifeq ($(SOLUTION),1)
    APP_SOURCE := $(EX)/solution.c
    PROGRAM    := build/$(EX)-solution
else ifeq ($(EXAMPLE),1)
    APP_SOURCE := $(EX)/example.c
    PROGRAM    := build/$(EX)-example
else
    APP_SOURCE := $(EX)/exercise.c
    PROGRAM    := build/$(EX)
endif

# ---------------------------------------------------------------------------
# FreeRTOS kernel files (the same set the official Posix_GCC demo uses)
# ---------------------------------------------------------------------------

# The portable kernel: identical on every CPU.
KERNEL_SOURCES := \
    $(FREERTOS_KERNEL)/tasks.c \
    $(FREERTOS_KERNEL)/queue.c \
    $(FREERTOS_KERNEL)/list.c \
    $(FREERTOS_KERNEL)/timers.c \
    $(FREERTOS_KERNEL)/event_groups.c

# The "port": the CPU-specific part. For the Linux simulator it lives in
# portable/ThirdParty/GCC/Posix. On a Cortex-M4F it would be
# portable/GCC/ARM_CM4F/port.c instead.
PORT_DIR := $(FREERTOS_KERNEL)/portable/ThirdParty/GCC/Posix

PORT_SOURCES := \
    $(PORT_DIR)/port.c \
    $(PORT_DIR)/utils/wait_for_event.c

# Heap implementation: heap_4 = first-fit allocator with free-block merging,
# working inside one static array of configTOTAL_HEAP_SIZE bytes.
# It is the usual choice on MCUs. (The official demo uses heap_3, which
# just wraps malloc(); either works here.)
HEAP_SOURCE := $(FREERTOS_KERNEL)/portable/MemMang/heap_4.c

# Our own shared code.
COMMON_SOURCES := common/main_helpers.c

ALL_SOURCES := $(APP_SOURCE) $(COMMON_SOURCES) $(KERNEL_SOURCES) \
               $(PORT_SOURCES) $(HEAP_SOURCE)

# ---------------------------------------------------------------------------
# Compiler settings
# ---------------------------------------------------------------------------

CC = gcc

# -I.            finds FreeRTOSConfig.h (in this folder)
# -Icommon       finds main_helpers.h
# -I.../include  finds FreeRTOS.h, task.h, queue.h, semphr.h ...
# -I$(PORT_DIR)  finds portmacro.h for the POSIX port
INCLUDE_DIRS := \
    -I. \
    -Icommon \
    -I$(FREERTOS_KERNEL)/include \
    -I$(PORT_DIR) \
    -I$(PORT_DIR)/utils

# -g -O0     debug info, no optimisation: easy to step through with gdb
# -Wall      warn about likely mistakes
# -pthread   the POSIX port runs every task as a Linux thread
CFLAGS  := -g -O0 -Wall -pthread $(INCLUDE_DIRS)
LDFLAGS := -pthread

# ---------------------------------------------------------------------------
# Rules
# ---------------------------------------------------------------------------

.PHONY: all run example clean check-kernel check-exercise

all: $(PROGRAM)

# Stop early, with a clear message, if the kernel is missing.
check-kernel:
	@if [ ! -f "$(FREERTOS_KERNEL)/tasks.c" ]; then \
	    echo "FreeRTOS kernel not found in $(FREERTOS_KERNEL)"; \
	    echo "Clone it first (see README.md, Setup), or pass FREERTOS_KERNEL=/path"; \
	    exit 1; \
	fi

# Stop early if EX names a folder that does not exist.
check-exercise:
	@if [ ! -f "$(APP_SOURCE)" ]; then \
	    echo "Cannot find $(APP_SOURCE). Exercises are:"; \
	    ls -d [0-9][0-9]-*; \
	    exit 1; \
	fi

$(PROGRAM): check-kernel check-exercise $(ALL_SOURCES) FreeRTOSConfig.h common/main_helpers.h
	@mkdir -p build
	$(CC) $(CFLAGS) $(ALL_SOURCES) -o $(PROGRAM) $(LDFLAGS)
	@echo "Built $(PROGRAM)"

run: $(PROGRAM)
	./$(PROGRAM)

# timeout ends with status 124 when it had to stop the program: that is normal here.
example:
	@$(MAKE) -s EX=$(EX) EXAMPLE=1 all
	@timeout -s INT 3 ./build/$(EX)-example || [ $$? = 124 ]

clean:
	rm -rf build
