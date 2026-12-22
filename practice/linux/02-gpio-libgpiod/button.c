/*
 * button (starter, libgpiod v1) - wait for PB1 edges with poll().
 *
 * Usage: button [chip-name] [line]     default: gpiochip0 51 (MIO51 = PB1)
 *
 * Goal: print every edge with its kernel timestamp, stop after 5 presses
 * (rising edges: PB1 reads 1 when pressed), print a line every 10 s when
 * nothing happens.
 *
 * Stop the myled_irq driver first, it owns line 51:
 *     /etc/init.d/S30myled stop
 *
 * Fill in the TODOs, then compare: diff -u button.c button_solution.c
 * Stuck? Hints: practice/visual/gpio-lines.html, "Your turn".
 */
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gpiod.h>

#define DEFAULT_CHIP        "gpiochip0"
#define DEFAULT_BUTTON_LINE 51
#define CONSUMER            "ex02-button"
#define PRESSES_TO_EXIT     5
#define POLL_TIMEOUT_MS     10000

/* (Given.) */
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

static void print_event(const struct gpiod_line_event *event)
{
	/* TODO: print the time of the event, and whether it is a rising edge
	 *       (pressed) or a falling edge (released). README, "Expected output". */
	(void)event;
}

int main(int argc, char *argv[])
{
	const char *chip_name = DEFAULT_CHIP;
	unsigned int button_line_number = DEFAULT_BUTTON_LINE;
	struct gpiod_line_event event;
	struct pollfd poll_entry;
	int presses = 0;

	if (argc >= 2) {
		chip_name = argv[1];
	}
	if (argc >= 3) {
		if (parse_line_number(argv[2], &button_line_number) != 0) {
			return 1;
		}
	}

	/* TODO: open the chip and get the line (same as blink). */

	/* TODO: ask for events on both edges. Handle a busy line as in blink. */

	/* TODO: wait for events until there were PRESSES_TO_EXIT presses.
	 *       Print each event. Print "still waiting" after POLL_TIMEOUT_MS
	 *       without one. A signal (EINTR) is not an error: wait again. */

	/* TODO: give the line back and close the chip. */

	(void)event;
	(void)poll_entry;
	(void)print_event;
	printf("TODO: wait for %d presses on %s line %u\n",
	       PRESSES_TO_EXIT, chip_name, button_line_number);
	return presses;
}
