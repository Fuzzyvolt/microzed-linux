# Exercise 08: check the boot files. Everything runs on the laptop, except the example.
#
#   make                 build your exercise.c with test.c and run the checks
#   make solution        the same with solution.c
#   make run             check the files of your own build with your code
#                        (another folder: make run DIR=/media/$USER/boot)
#   make example         laptop: the lesson's example as process 1 of its own small world
#   make push-example    the example for the board, as /root/ex08/example
#   make diff            your code against the model solution
#   make clean

BR    ?= $(HOME)/br-microzed
BOARD ?= 10.0.0.134
DIR   ?= $(BR)/images

ifeq ($(origin CC),default)
CC = $(BR)/host/bin/arm-linux-gcc
endif

HOSTCC ?= gcc
CFLAGS ?= -Wall -Wextra -O2
TFLAGS  = -Wall -Wextra -Wconversion -std=gnu11 -g -O1 -I../../c-katas/common
SAN    ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined
RUN    ?= setarch $(shell uname -m) -R

test:
	$(HOSTCC) $(TFLAGS) $(SAN) -o test_exercise test.c exercise.c crc32.c
	$(RUN) ./test_exercise

solution:
	$(HOSTCC) $(TFLAGS) $(SAN) -o test_solution test.c solution.c crc32.c
	$(RUN) ./test_solution

run:
	$(HOSTCC) $(CFLAGS) -o bootcheck main.c exercise.c crc32.c
	./bootcheck $(DIR)

# unshare gives the program its own process numbers, so it is process 1 there,
# and its reboot() ends only this small world. It needs sudo for that.
example:
	$(HOSTCC) $(CFLAGS) -o example_native example.c
	sudo unshare --pid --fork --mount-proc ./example_native || true

push-example:
	$(CC) $(CFLAGS) -o example example.c
	ssh root@$(BOARD) mkdir -p /root/ex08
	scp -O example root@$(BOARD):/root/ex08/

diff:
	-diff -u exercise.c solution.c

clean:
	rm -f test_exercise test_solution bootcheck example example_native

.PHONY: test solution run example push-example diff clean
