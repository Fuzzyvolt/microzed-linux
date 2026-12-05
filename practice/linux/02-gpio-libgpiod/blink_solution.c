/*
 * blink (model solution, libgpiod v1) - blink LED D3 ten times, then exit.
 *
 * Usage: blink [chip-name] [line]      default: gpiochip0 47 (MIO47 = LED D3)
 *
 * Stop the myled_irq driver first, it owns line 47:
 *     /etc/init.d/S30myled stop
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

/* Turn a command line argument like "47" into a line number. */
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
	struct gpiod_chip *chip;
	struct gpiod_line *led;
	int ret;
	int i;

	if (argc >= 2) {
		chip_name = argv[1];
	}
	if (argc >= 3) {
		if (parse_line_number(argv[2], &led_line_number) != 0) {
			return 1;
		}
	}

	/* Step 1: open the GPIO controller (/dev/gpiochip0). */
	chip = gpiod_chip_open_by_name(chip_name);
	if (chip == NULL) {
		perror(chip_name);
		return 1;
	}

	/* Step 2: get a handle for one line. This does not reserve it yet. */
	led = gpiod_chip_get_line(chip, led_line_number);
	if (led == NULL) {
		perror("gpiod_chip_get_line");
		gpiod_chip_close(chip);
		return 1;
	}

	/* Step 3: reserve the line as an output, starting at 0 (LED off).
	 * This is where "Device or resource busy" shows up if a driver
	 * (myled_irq) or another program already owns the line. */
	ret = gpiod_line_request_output(led, CONSUMER, 0);
	if (ret < 0) {
		if (errno == EBUSY) {
			fprintf(stderr, "line %u is busy: run /etc/init.d/S30myled stop first\n",
				led_line_number);
		} else {
			perror("gpiod_line_request_output");
		}
		gpiod_chip_close(chip);
		return 1;
	}

	printf("Blinking %s line %u, %d times\n", chip_name, led_line_number, BLINK_COUNT);

	for (i = 0; i < BLINK_COUNT; i++) {
		gpiod_line_set_value(led, 1);
		usleep(HALF_PERIOD_US);
		gpiod_line_set_value(led, 0);
		usleep(HALF_PERIOD_US);
	}

	/* Step 4: give the line back, then close the chip. */
	gpiod_line_release(led);
	gpiod_chip_close(chip);
	printf("Done\n");
	return 0;
}
