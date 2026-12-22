# Exercise 02: GPIO from user space with libgpiod.
#
#   make                 build blink and button (your versions, libgpiod v1)
#   make solution        build blink_solution and button_solution
#   make push            build, then copy blink and button to the board (/root/ex02/)
#   make push-solution   same with the solutions
#   make example         build the lesson's example (a staircase light)
#   make push-example    same, then copy it to the board (/root/ex02/example)
#   make native          laptop: build the v1 solutions with gcc (needs libgpiod-dev 1.6)
#   make v2              laptop: build solution_v2.c as button_v2 (needs libgpiod 2.x headers)
#   make clean
#
# The Buildroot cross compiler finds libgpiod in its own sysroot (staging),
# so -lgpiod is enough.

BR    ?= $(HOME)/br-microzed
BOARD ?= 10.0.0.134

# Make always has a CC (default "cc"), so "CC ?= ..." would never apply.
# Use the board's cross compiler unless CC was given (make CC=gcc).
ifeq ($(origin CC),default)
CC = $(BR)/host/bin/arm-linux-gcc
endif

CFLAGS ?= -Wall -Wextra -O2
LDLIBS  = -lgpiod

all: blink button

blink: blink.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

button: button.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

solution: blink_solution button_solution

blink_solution: blink_solution.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

button_solution: button_solution.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

push: blink button
	ssh root@$(BOARD) mkdir -p /root/ex02
	scp -O blink button root@$(BOARD):/root/ex02/

push-solution: blink_solution button_solution
	ssh root@$(BOARD) mkdir -p /root/ex02
	scp -O blink_solution button_solution root@$(BOARD):/root/ex02/

example: example.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

push-example: example
	ssh root@$(BOARD) mkdir -p /root/ex02
	scp -O example root@$(BOARD):/root/ex02/

native:
	gcc $(CFLAGS) -o blink_native blink_solution.c $(LDLIBS)
	gcc $(CFLAGS) -o button_native button_solution.c $(LDLIBS)

v2:
	gcc $(CFLAGS) -o button_v2 solution_v2.c $(LDLIBS)

clean:
	rm -f example blink button blink_solution button_solution blink_native button_native button_v2

.PHONY: all solution push push-solution push-example native v2 clean
