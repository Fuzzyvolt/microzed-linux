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
	/* TODO: print event->ts (tv_sec, tv_nsec) and whether event_type is
	 *       GPIOD_LINE_EVENT_RISING_EDGE or GPIOD_LINE_EVENT_FALLING_EDGE. */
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

	/* TODO: request the line for events on both edges:
	 *       gpiod_line_request_both_edges_events(line, CONSUMER).
	 *       Handle EBUSY like in blink. */

	/* TODO: get the event file descriptor: gpiod_line_event_get_fd(line). */

	/* TODO: loop until presses == PRESSES_TO_EXIT:
	 *   - fill poll_entry (fd, events = POLLIN, revents = 0)
	 *   - ready = poll(&poll_entry, 1, POLL_TIMEOUT_MS)
	 *   - ready < 0:  EINTR -> poll again; anything else -> error, stop
	 *   - ready == 0: timeout, print "still waiting"
	 *   - ready > 0:  gpiod_line_event_read(line, &event), print_event(),
	 *                 count a press on a rising edge */

	/* TODO: release the line and close the chip. */

	(void)event;
	(void)poll_entry;
	(void)print_event;
	printf("TODO: wait for %d presses on %s line %u\n",
	       PRESSES_TO_EXIT, chip_name, button_line_number);
	return presses;
}
