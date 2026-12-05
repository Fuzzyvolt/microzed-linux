SRCS_EXTRA =
include ../common/kata.mk

# make where: compile the part 2 quiz and show which section the compiler
# put each item in. -fno-pie makes the output look like firmware (without
# it, "greeting" goes to .data.rel.local, which is still a kind of .data).
.PHONY: where
where:
	$(CC) -std=c11 -O0 -fno-pie -c where.c -o where.o
	@echo
	@echo "--- symbols: address, flags, SECTION, size, name"
	@objdump -t where.o | grep -E ' (counter|limit|zeroed|table|greeting|banner|tick|calls[.0-9]*|seed[.0-9]*)$$'
	@echo
	@echo "--- the bytes in .rodata (table, then the string literal)"
	@objdump -s -j .rodata where.o | tail -n +4
	@echo
	@echo "--- section sizes"
	@size where.o
	@rm -f where.o
