/*
 * button (model solution, libgpiod v1) - wait for PB1 edges with poll().
 *
 * Usage: button [chip-name] [line]     default: gpiochip0 51 (MIO51 = PB1)
 *
 * Prints every edge with its kernel timestamp. Stops after 5 presses
 * (rising edges: PB1 reads 1 when pressed). Prints a line every 10 s
 * when nothing happens, to show the poll() timeout.
 *
 * Stop the myled_irq driver first, it owns line 51:
 *     /etc/init.d/S30myled stop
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
	const char *edge_name;

	if (event->event_type == GPIOD_LINE_EVENT_RISING_EDGE) {
		edge_name = "rising  (pressed)";
	} else {
		edge_name = "falling (released)";
	}

	/* ts is a struct timespec: seconds + nanoseconds, taken by the kernel
	 * when the interrupt came in, not when we read the event. */
	printf("%ld.%09ld  %s\n", (long)event->ts.tv_sec, (long)event->ts.tv_nsec, edge_name);
}

int main(int argc, char *argv[])
{
	const char *chip_name = DEFAULT_CHIP;
	unsigned int button_line_number = DEFAULT_BUTTON_LINE;
	struct gpiod_chip *chip;
	struct gpiod_line *button;
	struct gpiod_line_event event;
	struct pollfd poll_entry;
	int event_fd;
	int ready;
	int ret;
	int presses = 0;
	int exit_code = 0;

	if (argc >= 2) {
		chip_name = argv[1];
	}
	if (argc >= 3) {
		if (parse_line_number(argv[2], &button_line_number) != 0) {
			return 1;
		}
	}

	chip = gpiod_chip_open_by_name(chip_name);
	if (chip == NULL) {
		perror(chip_name);
		return 1;
	}

	button = gpiod_chip_get_line(chip, button_line_number);
	if (button == NULL) {
		perror("gpiod_chip_get_line");
		gpiod_chip_close(chip);
		return 1;
	}

	/* Reserve the line as an input with interrupts on both edges.
	 * From now on the kernel queues one event per edge for us. */
	ret = gpiod_line_request_both_edges_events(button, CONSUMER);
	if (ret < 0) {
		if (errno == EBUSY) {
			fprintf(stderr, "line %u is busy: run /etc/init.d/S30myled stop first\n",
				button_line_number);
		} else {
			perror("gpiod_line_request_both_edges_events");
		}
		gpiod_chip_close(chip);
		return 1;
	}

	/* The events arrive on a file descriptor. poll() sleeps until it is
	 * readable (an event is queued) or the timeout expires. */
	event_fd = gpiod_line_event_get_fd(button);
	if (event_fd < 0) {
		fprintf(stderr, "no event file descriptor\n");
		gpiod_line_release(button);
		gpiod_chip_close(chip);
		return 1;
	}

	printf("Waiting for PB1 (%s line %u). %d presses to exit.\n",
	       chip_name, button_line_number, PRESSES_TO_EXIT);

	while (presses < PRESSES_TO_EXIT) {
		poll_entry.fd = event_fd;
		poll_entry.events = POLLIN;
		poll_entry.revents = 0;

		ready = poll(&poll_entry, 1, POLL_TIMEOUT_MS);

		if (ready < 0) {
			if (errno == EINTR) {
				continue;	/* a signal woke us up: just poll again */
			}
			perror("poll");
			exit_code = 1;
			break;
		}

		if (ready == 0) {
			printf("no edge in %d s, still waiting\n", POLL_TIMEOUT_MS / 1000);
			continue;
		}

		/* ready > 0: one event is waiting. Read exactly one.
		 * (If several are queued, poll() returns at once next time.) */
		ret = gpiod_line_event_read(button, &event);
		if (ret < 0) {
			perror("gpiod_line_event_read");
			exit_code = 1;
			break;
		}

		print_event(&event);

		if (event.event_type == GPIOD_LINE_EVENT_RISING_EDGE) {
			presses = presses + 1;
		}
	}

	gpiod_line_release(button);
	gpiod_chip_close(chip);
	printf("Counted %d rising edges, bye\n", presses);
	return exit_code;
}
