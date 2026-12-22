# Exercise 01: read the XADC through IIO sysfs.
#
#   make                 build xadc_read (your version, from xadc_read.c)
#   make solution        build xadc_read_solution (from solution.c)
#   make push            build, then copy xadc_read to the board (/root/ex01/)
#   make push-solution   same with xadc_read_solution
#   make native          build both for the laptop, reading ./fake-iio
#                        (create it first: sh make-fake-iio.sh)
#   make example         laptop: build and run the lesson's example (network speeds)
#   make push-example    build it for the board, then copy it there (/root/ex01/example)
#   make clean
#
# Override on the command line, for example: make push BOARD=10.0.0.135

BR    ?= $(HOME)/br-microzed
BOARD ?= 10.0.0.134

# Make always has a CC (default "cc"), so "CC ?= ..." would never apply.
# Use the board's cross compiler unless CC was given on the command line
# or in the environment (for example: make CC=gcc).
ifeq ($(origin CC),default)
CC = $(BR)/host/bin/arm-linux-gcc
endif

CFLAGS ?= -Wall -Wextra -O2

all: xadc_read

xadc_read: xadc_read.c
	$(CC) $(CFLAGS) -o $@ $<

solution: xadc_read_solution

xadc_read_solution: solution.c
	$(CC) $(CFLAGS) -o $@ $<

push: xadc_read
	ssh root@$(BOARD) mkdir -p /root/ex01
	scp -O xadc_read root@$(BOARD):/root/ex01/

push-solution: xadc_read_solution
	ssh root@$(BOARD) mkdir -p /root/ex01
	scp -O xadc_read_solution root@$(BOARD):/root/ex01/

# Laptop build: native gcc, IIO_DIR points at the fake tree.
native:
	gcc $(CFLAGS) -DIIO_DIR='"$(CURDIR)/fake-iio"' -o xadc_read_native xadc_read.c
	gcc $(CFLAGS) -DIIO_DIR='"$(CURDIR)/fake-iio"' -o xadc_read_solution_native solution.c

# The lesson's example. Every Linux has /sys/class/net, so it runs on both.
example:
	gcc $(CFLAGS) -o example_native example.c
	./example_native

push-example:
	$(CC) $(CFLAGS) -o example example.c
	ssh root@$(BOARD) mkdir -p /root/ex01
	scp -O example root@$(BOARD):/root/ex01/

clean:
	rm -f example example_native
	rm -f xadc_read xadc_read_solution xadc_read_native xadc_read_solution_native
	rm -rf fake-iio

.PHONY: all solution push push-solution native example push-example clean
