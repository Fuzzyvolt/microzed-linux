# Run every kata at once (from practice/c-katas):
#
#   make            your exercise.c files against the tests (keeps going after a failure)
#   make solutions  the model solutions (all must pass: a quick check of the kit itself)
#   make clean

KATAS := $(sort $(wildcard [0-9][0-9]-*))

.PHONY: all solutions clean

all:
	@for k in $(KATAS); do echo; echo "################ $$k"; $(MAKE) -s -C $$k test || true; done

solutions:
	@for k in $(KATAS); do echo; echo "################ $$k"; $(MAKE) -s -C $$k solution || exit 1; done

clean:
	@for k in $(KATAS); do $(MAKE) -s -C $$k clean; done
