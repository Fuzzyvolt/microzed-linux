# STM32H735G-DK track: run from practice/stm32
#
#   make vendor      fetch ST's register definitions (CMSIS), once, about 50 MB
#   make all         build every project, your exercise.c (keeps going after an error)
#   make solutions   build every project's model solution (all must build)
#   make clean
#
# Flashing and debugging are per project: see README.md.

# Pinned versions, so everyone builds against the same headers.
CMSIS_DEVICE_TAG := v1.10.8
CMSIS_CORE_TAG   := v5.9.0_20250520

PROJECTS := $(sort $(wildcard [0-9][0-9]-*))

.PHONY: vendor all solutions clean

vendor: vendor/cmsis_device_h7 vendor/cmsis_core

# --sparse + "sparse-checkout set Include": only the Include folder is downloaded.
vendor/cmsis_device_h7:
	git -c advice.detachedHead=false clone --depth 1 --branch $(CMSIS_DEVICE_TAG) --filter=blob:none --sparse \
		https://github.com/STMicroelectronics/cmsis_device_h7.git $@
	git -C $@ sparse-checkout set Include

vendor/cmsis_core:
	git -c advice.detachedHead=false clone --depth 1 --branch $(CMSIS_CORE_TAG) --filter=blob:none --sparse \
		https://github.com/STMicroelectronics/cmsis_core.git $@
	git -C $@ sparse-checkout set Include

all:
	@for p in $(PROJECTS); do echo; echo "################ $$p"; $(MAKE) -s -C $$p || true; done

solutions:
	@for p in $(PROJECTS); do echo; echo "################ $$p"; $(MAKE) -s -C $$p solution || exit 1; done

clean:
	@for p in $(PROJECTS); do $(MAKE) -s -C $$p clean; done
