/*
 * Worked example for kata 06: a screen that switches itself off.
 * Read it with LESSON.md. Run it with: make example
 *
 * The screen goes dark after 10 seconds without a key press. Every key
 * press starts the 10 seconds again. The program never waits: it keeps
 * asking "has enough time passed?".
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "fake_hal.h"

#define SCREEN_OFF_MS 10000u

typedef struct {
    uint32_t last_key_ms;       /* the tick when a key was last pressed */
} screen_t;

static void screen_key_pressed(screen_t *s)
{
    s->last_key_ms = HAL_GetTick();
}

static bool screen_is_on(const screen_t *s)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - s->last_key_ms;

    return elapsed < SCREEN_OFF_MS;
}

/* The version almost everyone writes first. It has a bug. */
static bool screen_is_on_wrong(const screen_t *s)
{
    return HAL_GetTick() < s->last_key_ms + SCREEN_OFF_MS;
}

static void show(const screen_t *s, const char *what)
{
    printf("  tick %10u  %-22s screen %-4s (wrong version: %s)\n",
           (unsigned)HAL_GetTick(), what,
           screen_is_on(s) ? "ON" : "off",
           screen_is_on_wrong(s) ? "ON" : "off");
}

int main(void)
{
    screen_t screen;

    printf("A normal day:\n");
    fake_tick_set(1000u);
    screen_key_pressed(&screen);
    show(&screen, "key pressed");
    fake_tick_advance(9000u);
    show(&screen, "9 s later");
    screen_key_pressed(&screen);
    show(&screen, "key pressed again");
    fake_tick_advance(9999u);
    show(&screen, "9.999 s later");
    fake_tick_advance(1u);
    show(&screen, "10 s after the key");

    printf("\nAfter 49.7 days, just before the counter wraps to 0:\n");
    fake_tick_set(4294967000u);
    screen_key_pressed(&screen);
    show(&screen, "key pressed");
    fake_tick_advance(1000u);
    show(&screen, "1 s later (wrapped)");
    fake_tick_advance(9000u);
    show(&screen, "10 s after the key");
    return 0;
}
