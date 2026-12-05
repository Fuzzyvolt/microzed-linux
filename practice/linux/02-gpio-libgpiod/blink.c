/*
 * blink (starter, libgpiod v1) - blink LED D3 ten times, then exit.
 *
 * Usage: blink [chip-name] [line]      default: gpiochip0 47 (MIO47 = LED D3)
 *
 * Stop the myled_irq driver first, it owns line 47:
 *     /etc/init.d/S30myled stop
 *
 * Fill in the TODOs, then compare: diff -u blink.c blink_solution.c
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <gpiod.h>

#define DEFAULT_CHIP     "gpiochip0"
#define DEFAULT_LED_LINE 47
#define CONSUMER         "ex02-blink"	/* shows up in gpioinfo */
#define BLINK_COUNT      10
#define HALF_PERIOD_US   250000		/* 250 ms on, 250 ms off = 2 Hz */

/* Turn a command line argument like "47" into a line number. (Given.) */
static int parse_line_number(const char *text, unsigned int *line)
{
	char *end;
	unsigned long value;

	value = strtoul(text, &end, 0);
	if (end == text || *end != '\0') {
		fprintf(stderr, "not a line number: '%s'\n", text);
		return -1;
	}
	*line = (unsigned int)value;
	return 0;
}

int main(int argc, char *argv[])
{
	const char *chip_name = DEFAULT_CHIP;
	unsigned int led_line_number = DEFAULT_LED_LINE;
	struct gpiod_chip *chip = NULL;
	struct gpiod_line *led = NULL;

	if (argc >= 2) {
		chip_name = argv[1];
	}
	if (argc >= 3) {
		if (parse_line_number(argv[2], &led_line_number) != 0) {
			return 1;
		}
	}

	/* TODO step 1: open the chip by name with gpiod_chip_open_by_name().
	 *              On NULL: perror() and return 1. */

	/* TODO step 2: get the line with gpiod_chip_get_line(). */

	/* TODO step 3: request it as an output, initial value 0, with
	 *              gpiod_line_request_output(led, CONSUMER, 0).
	 *              If it fails and errno is EBUSY, print a hint about
	 *              S30myled. Close the chip before returning. */

	/* TODO step 4: loop BLINK_COUNT times: value 1, sleep, value 0, sleep
	 *              (gpiod_line_set_value, usleep). */

	/* TODO step 5: gpiod_line_release(), then gpiod_chip_close(). */

	(void)chip;
	(void)led;
	printf("TODO: blink %s line %u\n", chip_name, led_line_number);
	return 0;
}
