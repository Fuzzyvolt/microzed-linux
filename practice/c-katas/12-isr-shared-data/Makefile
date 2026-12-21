# Kata 12 builds two test programs, because ThreadSanitizer cannot be
# combined with AddressSanitizer in one program:
#
#   test_irq     parts 1-2: AddressSanitizer + UBSan, like the other katas
#   test_queue   part 3:    ThreadSanitizer, which finds data races
#
#   make            both, with your exercise.c
#   make solution   both, with the model solution.c
#   make example    the worked example of practice/visual/isr-shared-data.html
#   make diff       your exercise.c next to solution.c
#   make SAN= TSAN= without any sanitizer (faster, hides the bugs this kata is about)

CC     ?= gcc
CFLAGS ?= -Wall -Wextra -Wconversion -std=c11 -g -O1
CFLAGS += -I../common -pthread

# Linux only: the sanitizers, and "setarch -R" (address randomisation off for
# this one program; some gcc versions' sanitizers fail to start without it on
# recent kernels).
UNAME := $(shell uname -s)
ifeq ($(UNAME),Linux)
SAN  ?= -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
TSAN ?= -fsanitize=thread
RUN  ?= setarch $(shell uname -m) -R
endif

GIVEN = fake_hw.c

.PHONY: test solution example diff clean

# Run both programs even if the first one fails; fail if either failed.
test:
	$(CC) $(CFLAGS) $(SAN) -o test_irq_exercise test_irq.c exercise.c $(GIVEN)
	$(CC) $(CFLAGS) $(TSAN) -o test_queue_exercise test_queue.c exercise.c $(GIVEN)
	@rc=0; $(RUN) ./test_irq_exercise || rc=1; echo; $(RUN) ./test_queue_exercise || rc=1; exit $$rc

solution:
	$(CC) $(CFLAGS) $(SAN) -o test_irq_solution test_irq.c solution.c $(GIVEN)
	$(CC) $(CFLAGS) $(TSAN) -o test_queue_solution test_queue.c solution.c $(GIVEN)
	@rc=0; $(RUN) ./test_irq_solution || rc=1; echo; $(RUN) ./test_queue_solution || rc=1; exit $$rc

example:
	$(CC) $(CFLAGS) $(SAN) -o run_example example.c
	$(RUN) ./run_example

diff:
	-diff -u exercise.c solution.c

clean:
	rm -f test_irq_exercise test_queue_exercise test_irq_solution test_queue_solution run_example *.exe
