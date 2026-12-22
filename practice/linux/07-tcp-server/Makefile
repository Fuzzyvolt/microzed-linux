# Exercise 07: a small measurement server (threads and sockets).
#
#   make                 laptop: build your exercise.c with test.c and run the checks
#   make solution        laptop: the same with solution.c
#   make run             laptop: run the whole server with your code (port 5007)
#   make example         laptop: build and run the lesson's example (port 8000)
#   make push            build the server for the board, copy it to /root/ex07/server
#   make push-solution   the same with the model solution, as /root/ex07/server_solution
#   make push-example    the example, as /root/ex07/example
#   make diff            your code against the model solution
#   make clean
#
# The checks run with AddressSanitizer (reading or writing past the end of an
# array). When they all pass, some run again with ThreadSanitizer (two threads
# use the same data without a lock). See c-katas/common/kata.mk for "setarch -R".
#
# Override on the command line, for example: make push BOARD=10.0.0.135

BR    ?= $(HOME)/br-microzed
BOARD ?= 10.0.0.134

ifeq ($(origin CC),default)
CC = $(BR)/host/bin/arm-linux-gcc
endif

HOSTCC ?= gcc
CFLAGS ?= -Wall -Wextra -O2
TFLAGS  = -Wall -Wextra -Wconversion -g -O1 -pthread -I../../c-katas/common
RUN    ?= setarch $(shell uname -m) -R

test: ; @$(MAKE) --no-print-directory check-with WITH=exercise
solution: ; @$(MAKE) --no-print-directory check-with WITH=solution

check-with:
	$(HOSTCC) $(TFLAGS) -fsanitize=address,undefined -o test_$(WITH) test.c $(WITH).c
	$(HOSTCC) $(TFLAGS) -fsanitize=thread -o race_$(WITH) test.c $(WITH).c
	$(RUN) ./test_$(WITH)
	$(RUN) ./race_$(WITH) race

run:
	$(HOSTCC) $(CFLAGS) -pthread -o server_native main.c exercise.c
	./server_native

example:
	$(HOSTCC) $(CFLAGS) -pthread -o example_native example.c
	./example_native

push:
	$(CC) $(CFLAGS) -pthread -o server main.c exercise.c
	ssh root@$(BOARD) mkdir -p /root/ex07
	scp -O server root@$(BOARD):/root/ex07/

push-solution:
	$(CC) $(CFLAGS) -pthread -o server_solution main.c solution.c
	ssh root@$(BOARD) mkdir -p /root/ex07
	scp -O server_solution root@$(BOARD):/root/ex07/

push-example:
	$(CC) $(CFLAGS) -pthread -o example example.c
	ssh root@$(BOARD) mkdir -p /root/ex07
	scp -O example root@$(BOARD):/root/ex07/

diff:
	-diff -u exercise.c solution.c

clean:
	rm -f test_exercise test_solution race_exercise race_solution
	rm -f server server_solution server_native example example_native

.PHONY: test solution check-with run example push push-solution push-example diff clean
