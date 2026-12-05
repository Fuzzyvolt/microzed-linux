# Kata 13 is built for debugging, not with the sanitizers:
#   -O0          variables stay in memory where gdb can show and watch them
#   -fno-pie -no-pie   fixed addresses, so the pc the fault handler prints
#                works directly with addr2line
#   SAN empty    no sanitizers: practise the tools you also have on a board
#                (and AddressSanitizer would miss most of these bugs anyway,
#                see README.md, "Check yourself" 4)
CFLAGS ?= -Wall -Wextra -Wconversion -std=c11 -g -O0 -fno-pie -no-pie
SAN :=
SRCS_EXTRA =
include ../common/kata.mk
