# Project 10: timers.c (pins and the capture interrupt) is given; you write
# the timer set-up and the maths. The LEDs and the tick come from common/.
GIVEN_SRCS  = main.c timers.c
COMMON_SRCS = leds.c tick.c uart.c
include ../common/stm32.mk

# The maths half of exercise.c also runs on the laptop, no board needed:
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
