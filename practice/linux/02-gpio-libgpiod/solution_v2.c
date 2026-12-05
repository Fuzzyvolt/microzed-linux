/*
 * button_v2 (model solution, libgpiod v2.x) - the v1 exercises ported to v2.
 *
 * Requests the LED and the button in ONE request: the LED as an output,
 * the button as an input with both edges. Waits for edges with poll() on
 * the request's file descriptor, prints them, and toggles the LED on each
 * press. Stops after 5 presses.
 *
 * Usage: button_v2 [chip-path] [led-offset] [button-offset]
 *        default: /dev/gpiochip0 47 51
 *
 * NOT for the board: its Buildroot has libgpiod v1 only. Build it on a
 * machine with libgpiod 2.x headers (README, "Optional: libgpiod v2").
 */
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gpiod.h>

#define DEFAULT_CHIP_PATH   "/dev/gpiochip0"
#define DEFAULT_LED_LINE    47
#define DEFAULT_BUTTON_LINE 51
#define CONSUMER            "ex02-v2"
#define PRESSES_TO_EXIT     5
#define POLL_TIMEOUT_MS     10000
#define EVENT_BUFFER_SIZE   16	/* read up to 16 queued edges at once */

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

/*
 * Build the request: one gpiod_line_settings object per kind of line,
 * both added to one gpiod_line_config, then gpiod_chip_request_lines().
 * The request keeps its own copy of the settings, so everything except
 * the request itself is freed before returning.
 * Returns the request, or NULL on error.
 */
static struct gpiod_line_request *request_lines(struct gpiod_chip *chip,
						unsigned int led_offset,
						unsigned int button_offset)
{
	struct gpiod_line_settings *led_settings = NULL;
	struct gpiod_line_settings *button_settings = NULL;
	struct gpiod_line_config *line_config = NULL;
	struct gpiod_request_config *request_config = NULL;
	struct gpiod_line_request *request = NULL;
	int ret;

	led_settings = gpiod_line_settings_new();
	button_settings = gpiod_line_settings_new();
	line_config = gpiod_line_config_new();
	request_config = gpiod_request_config_new();
	if (led_settings == NULL || button_settings == NULL ||
	    line_config == NULL || request_config == NULL) {
		perror("out of memory");
		goto cleanup;
	}

	/* LED: output, starts inactive (off). */
	gpiod_line_settings_set_direction(led_settings, GPIOD_LINE_DIRECTION_OUTPUT);
	gpiod_line_settings_set_output_value(led_settings, GPIOD_LINE_VALUE_INACTIVE);

	/* Button: input, events on both edges. */
	gpiod_line_settings_set_direction(button_settings, GPIOD_LINE_DIRECTION_INPUT);
	gpiod_line_settings_set_edge_detection(button_settings, GPIOD_LINE_EDGE_BOTH);

	/* Attach each settings object to its line offset (an array of 1 here). */
	ret = gpiod_line_config_add_line_settings(line_config, &led_offset, 1, led_settings);
	if (ret < 0) {
		perror("add LED settings");
		goto cleanup;
	}
	ret = gpiod_line_config_add_line_settings(line_config, &button_offset, 1, button_settings);
	if (ret < 0) {
		perror("add button settings");
		goto cleanup;
	}

	gpiod_request_config_set_consumer(request_config, CONSUMER);

	request = gpiod_chip_request_lines(chip, request_config, line_config);
	if (request == NULL) {
		if (errno == EBUSY) {
			fprintf(stderr, "lines busy: run /etc/init.d/S30myled stop first\n");
		} else {
			perror("gpiod_chip_request_lines");
		}
	}

cleanup:
	if (request_config != NULL) {
		gpiod_request_config_free(request_config);
	}
	if (line_config != NULL) {
		gpiod_line_config_free(line_config);
	}
	if (button_settings != NULL) {
		gpiod_line_settings_free(button_settings);
	}
	if (led_settings != NULL) {
		gpiod_line_settings_free(led_settings);
	}
	return request;
}

static void print_event(struct gpiod_edge_event *event)
{
	uint64_t timestamp_ns;
	unsigned long long seconds;
	unsigned long long nanoseconds;
	unsigned int offset;
	const char *edge_name;

	timestamp_ns = gpiod_edge_event_get_timestamp_ns(event);
	seconds = timestamp_ns / 1000000000ULL;
	nanoseconds = timestamp_ns % 1000000000ULL;
	offset = gpiod_edge_event_get_line_offset(event);

	if (gpiod_edge_event_get_event_type(event) == GPIOD_EDGE_EVENT_RISING_EDGE) {
		edge_name = "rising  (pressed)";
	} else {
		edge_name = "falling (released)";
	}

	printf("%llu.%09llu  line %u  %s\n", seconds, nanoseconds, offset, edge_name);
}

int main(int argc, char *argv[])
{
	const char *chip_path = DEFAULT_CHIP_PATH;
	unsigned int led_offset = DEFAULT_LED_LINE;
	unsigned int button_offset = DEFAULT_BUTTON_LINE;
	struct gpiod_chip *chip = NULL;
	struct gpiod_line_request *request = NULL;
	struct gpiod_edge_event_buffer *event_buffer = NULL;
	struct gpiod_edge_event *event;
	struct pollfd poll_entry;
	enum gpiod_line_value led_value = GPIOD_LINE_VALUE_INACTIVE;
	int request_fd;
	int ready;
	int event_count;
	int i;
	int presses = 0;
	int exit_code = 1;

	if (argc >= 2) {
		chip_path = argv[1];
	}
	if (argc >= 3) {
		if (parse_line_number(argv[2], &led_offset) != 0) {
			return 1;
		}
	}
	if (argc >= 4) {
		if (parse_line_number(argv[3], &button_offset) != 0) {
			return 1;
		}
	}

	/* v2 opens the chip by path, not by name. */
	chip = gpiod_chip_open(chip_path);
	if (chip == NULL) {
		perror(chip_path);
		return 1;
	}

	request = request_lines(chip, led_offset, button_offset);
	if (request == NULL) {
		goto cleanup;
	}

	event_buffer = gpiod_edge_event_buffer_new(EVENT_BUFFER_SIZE);
	if (event_buffer == NULL) {
		perror("gpiod_edge_event_buffer_new");
		goto cleanup;
	}

	request_fd = gpiod_line_request_get_fd(request);

	printf("Waiting for presses on %s line %u (LED on line %u). %d presses to exit.\n",
	       chip_path, button_offset, led_offset, PRESSES_TO_EXIT);

	while (presses < PRESSES_TO_EXIT) {
		poll_entry.fd = request_fd;
		poll_entry.events = POLLIN;
		poll_entry.revents = 0;

		ready = poll(&poll_entry, 1, POLL_TIMEOUT_MS);
		if (ready < 0) {
			if (errno == EINTR) {
				continue;
			}
			perror("poll");
			goto cleanup;
		}
		if (ready == 0) {
			printf("no edge in %d s, still waiting\n", POLL_TIMEOUT_MS / 1000);
			continue;
		}

		/* v2 reads all queued events at once (up to the buffer size). */
		event_count = gpiod_line_request_read_edge_events(request, event_buffer,
								  EVENT_BUFFER_SIZE);
		if (event_count < 0) {
			perror("gpiod_line_request_read_edge_events");
			goto cleanup;
		}

		for (i = 0; i < event_count; i++) {
			/* The event belongs to the buffer: do not free it. */
			event = gpiod_edge_event_buffer_get_event(event_buffer, i);
			print_event(event);

			if (gpiod_edge_event_get_event_type(event) == GPIOD_EDGE_EVENT_RISING_EDGE) {
				presses = presses + 1;

				if (led_value == GPIOD_LINE_VALUE_INACTIVE) {
					led_value = GPIOD_LINE_VALUE_ACTIVE;
				} else {
					led_value = GPIOD_LINE_VALUE_INACTIVE;
				}
				gpiod_line_request_set_value(request, led_offset, led_value);
			}
		}
	}

	printf("Counted %d rising edges, bye\n", presses);
	exit_code = 0;

cleanup:
	if (event_buffer != NULL) {
		gpiod_edge_event_buffer_free(event_buffer);
	}
	if (request != NULL) {
		gpiod_line_request_release(request);
	}
	gpiod_chip_close(chip);
	return exit_code;
}
