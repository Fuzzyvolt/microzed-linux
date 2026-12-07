# Project 09: kata 16's settings store on the chip's own flash, the reset
# cause, and the independent watchdog. You write the flash driver, the
# reset-cause decoding and the watchdog (exercise.c); main.c is given.
#
# The store itself is kata 16's model solution. To run YOUR kata 16 code
# on the chip instead:
#   make STORE_SRC=../../c-katas/16-settings-flash/exercise.c flash
KATA16    := ../../c-katas/16-settings-flash
STORE_SRC ?= $(KATA16)/solution.c

GIVEN_SRCS  = main.c $(STORE_SRC) $(KATA16)/settings_given.c
COMMON_SRCS = leds.c tick.c uart.c button.c
include ../common/stm32.mk

# Kata 16's settings_store.h
CPPFLAGS += -I$(KATA16)
# Code only in sectors 0..5, and a .noinit section (see flash_wdg.ld).
LDFLAGS := $(subst $(COMMON)/stm32h735.ld,flash_wdg.ld,$(LDFLAGS))

# Part 1 (the reset-cause decoding) also runs on the laptop, no board needed:
#   make host            your exercise.c
#   make host-solution   the model solution
# Built with the sanitizers, like the C katas (make host SAN= to turn them off).
# "setarch -R": see c-katas/common/kata.mk.
HOST_CC     ?= gcc
HOST_CFLAGS ?= -std=c11 -Wall -Wextra -Wconversion -g -O1
SAN         ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
RUN         ?= setarch $(shell uname -m) -R

.PHONY: host host-solution

host:
	@mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) $(SAN) -DHOST_TEST -I. -o build/host_exercise host_test.c exercise.c
	$(RUN) ./build/host_exercise

host-solution:
	@mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) $(SAN) -DHOST_TEST -I. -o build/host_solution host_test.c solution.c
	$(RUN) ./build/host_solution
