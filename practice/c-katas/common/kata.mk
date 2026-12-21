# Shared rules for every kata. Each kata's Makefile sets SRCS_EXTRA (given
# helper files, may be empty) and includes this file.
#
#   make            build test.c + exercise.c (your code) and run the tests
#   make solution   build test.c + solution.c (the model answer) and run them
#   make example    build and run the worked example of LESSON.md (if there is one)
#   make diff       show the difference between your exercise.c and solution.c
#   make clean
#
# On Linux the tests are built with AddressSanitizer and UndefinedBehavior
# Sanitizer. They turn silent bugs into a clear error with a line number:
# reading past the end of a buffer, a size_t that wrapped to a huge number,
# or a shift that overflows a signed int ((buf[0] << 24) with buf[0] >= 0x80).
# Turn them off with: make SAN=

CC     ?= gcc
CFLAGS ?= -Wall -Wextra -Wconversion -std=c11 -g -O1
CFLAGS += -I../common

#
# RUN: on Linux the test runs under "setarch -R" (address randomisation off
# for this one program). Some gcc versions' AddressSanitizer hang at start-up
# now and then on recent kernels, which randomise addresses more than it
# expects; this avoids it. It changes nothing else.

UNAME := $(shell uname -s)
ifeq ($(UNAME),Linux)
SAN ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
RUN ?= setarch $(shell uname -m) -R
endif

.PHONY: test solution example diff clean

test:
	$(CC) $(CFLAGS) $(SAN) -o test_exercise test.c exercise.c $(SRCS_EXTRA)
	$(RUN) ./test_exercise

solution:
	$(CC) $(CFLAGS) $(SAN) -o test_solution test.c solution.c $(SRCS_EXTRA)
	$(RUN) ./test_solution

example:
	$(CC) $(CFLAGS) $(SAN) -o run_example example.c $(SRCS_EXTRA)
	$(RUN) ./run_example

diff:
	-diff -u exercise.c solution.c

clean:
	rm -f test_exercise test_solution run_example test_exercise.exe test_solution.exe run_example.exe
