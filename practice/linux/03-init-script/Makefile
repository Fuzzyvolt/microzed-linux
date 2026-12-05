# Exercise 03: an init script and a respawned daemon.
#
#   make push            copy your templogd and S92practice to the board,
#                        plus xadc_read (exercise 01's model solution)
#   make push-solution   same with solution/templogd and solution/S92practice
#   make check           shell syntax check of all scripts (sh -n), on the laptop
#
# The daemon needs /usr/bin/xadc_read. "push" uses exercise 01's model
# solution, so this exercise works even if yours is not finished.
# To use your own: make push XADC_BIN=../01-xadc-iio/xadc_read
#
# Nothing is started: run /etc/init.d/S92practice start on the board.

BOARD    ?= 10.0.0.134
XADC_BIN ?= ../01-xadc-iio/xadc_read_solution

SCRIPTS = templogd S92practice solution/templogd solution/S92practice

all: check

$(XADC_BIN):
	$(MAKE) -C ../01-xadc-iio solution

push: $(XADC_BIN)
	scp -O $(XADC_BIN) root@$(BOARD):/usr/bin/xadc_read
	scp -O templogd root@$(BOARD):/usr/bin/templogd
	scp -O S92practice root@$(BOARD):/etc/init.d/S92practice
	ssh root@$(BOARD) chmod 755 /usr/bin/xadc_read /usr/bin/templogd /etc/init.d/S92practice

push-solution: $(XADC_BIN)
	scp -O $(XADC_BIN) root@$(BOARD):/usr/bin/xadc_read
	scp -O solution/templogd root@$(BOARD):/usr/bin/templogd
	scp -O solution/S92practice root@$(BOARD):/etc/init.d/S92practice
	ssh root@$(BOARD) chmod 755 /usr/bin/xadc_read /usr/bin/templogd /etc/init.d/S92practice

check:
	for f in $(SCRIPTS); do sh -n $$f && echo "$$f: syntax OK"; done

.PHONY: all push push-solution check
