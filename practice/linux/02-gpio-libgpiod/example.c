/*
 * The worked example of practice/visual/gpio-lines.html: a staircase light.
 * LED D3 is on while you hold PB1, and for 3 seconds after you let go.
 * Run it on the board: make push-example, then stop the driver that owns the pins.
 * The page shows this file exactly, so change both together.
 */
#include <gpiod.h>
#include <poll.h>
#include <stdio.h>

#define LED 47
#define BUTTON 51
#define DOWN \
GPIOD_LINE_EVENT_RISING_EDGE
#define request_edges \
gpiod_line_request_both_edges_events

static struct gpiod_line *led;

static void light(int on)
{
    gpiod_line_set_value(led, on);
    puts(on ? "on" : "off");
}

int main(void)
{
    struct gpiod_chip *chip;
    struct gpiod_line *button;
    struct gpiod_line_event ev;
    struct pollfd p;
    int wait = -1;

    chip = gpiod_chip_open_by_name(
        "gpiochip0");
    if (chip == NULL)
        return 1;
    led = gpiod_chip_get_line(
        chip, LED);
    button = gpiod_chip_get_line(
        chip, BUTTON);
    if (led == NULL)
        return 1;
    if (button == NULL)
        return 1;

    if (gpiod_line_request_output(
            led, "stairs", 0) < 0 ||
        request_edges(
            button, "stairs") < 0) {
        perror("stairs");
        return 1;
    }
    p.fd = gpiod_line_event_get_fd(
        button);
    p.events = POLLIN;

    for (;;) {
        int n = poll(&p, 1, wait);
        if (n < 0)
            return 1;
        if (n == 0) {
            light(0);
            wait = -1;
            continue;
        }
        gpiod_line_event_read(
            button, &ev);
        if (ev.event_type == DOWN) {
            light(1);
            wait = -1;
        } else {
            wait = 3000;
        }
    }
}
