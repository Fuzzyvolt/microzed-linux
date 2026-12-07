# Project 07: ADC3 started by a timer, DMA into a double buffer, and the D-cache.
# adc_hw.c (clocks, timer, ADC scan) is given; you write the rest.
GIVEN_SRCS  = main.c adc_hw.c
COMMON_SRCS = leds.c tick.c uart.c
include ../common/stm32.mk

# The common linker script has only FLASH and DTCM, and DMA1 can't reach DTCM.
# adc_dma.ld adds AXI SRAM (section .dma_buffer) and includes the common script.
LDFLAGS := $(subst -T$(COMMON)/stm32h735.ld,-Tadc_dma.ld -L$(COMMON),$(LDFLAGS))
