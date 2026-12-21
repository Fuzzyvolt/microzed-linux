/*
 * Worked example for kata 07: a pedestrian crossing.
 * Read it with LESSON.md. Run it with: make example
 *
 *            button              5 s                 3 s
 *   CARS_GO --------> CARS_STOP ----> PEOPLE_WALK --------> CARS_GO
 *
 *   state         car light   walk sign
 *   CARS_GO       green       off
 *   CARS_STOP     red         off          (cars get time to stop)
 *   PEOPLE_WALK   red         on
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "fake_hal.h"

#define STOP_TIME_MS 5000u
#define WALK_TIME_MS 3000u

typedef enum {
    CARS_GO,
    CARS_STOP,
    PEOPLE_WALK
} crossing_state_t;

typedef struct {
    crossing_state_t state;
    uint32_t since_ms;          /* the tick when this state began */
} crossing_t;

/* One step: look at the button and the clock, maybe change state, return.
 * It is called again and again, and it never waits. */
static void crossing_step(crossing_t *c, bool button)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - c->since_ms;

    switch (c->state) {
    case CARS_GO:
        if (button) {
            c->state = CARS_STOP;
            c->since_ms = now;
        }
        break;

    case CARS_STOP:
        if (elapsed >= STOP_TIME_MS) {
            c->state = PEOPLE_WALK;
            c->since_ms = now;
        }
        break;

    case PEOPLE_WALK:
        if (elapsed >= WALK_TIME_MS) {
            c->state = CARS_GO;
            c->since_ms = now;
        }
        break;

    default:                    /* can't happen; if it does, stop the cars */
        c->state = CARS_STOP;
        c->since_ms = now;
        break;
    }
}

/* The lights depend only on the state. */
static void crossing_print(const crossing_t *c)
{
    static const char *const names[] = { "CARS_GO", "CARS_STOP", "PEOPLE_WALK" };
    bool car_green = (c->state == CARS_GO);
    bool walk_on = (c->state == PEOPLE_WALK);

    printf("  %5u ms  %-12s cars %-6s walk sign %s\n",
           (unsigned)HAL_GetTick(), names[c->state],
           car_green ? "green" : "red", walk_on ? "ON" : "off");
}

int main(void)
{
    crossing_t crossing;

    fake_tick_set(0u);
    crossing.state = CARS_GO;
    crossing.since_ms = HAL_GetTick();

    /* The "main loop": one step every 1000 ms. The button is pressed at 2 s,
     * and again at 4 s, when it changes nothing. */
    for (uint32_t second = 0; second <= 12u; second++) {
        bool button = (second == 2u) || (second == 4u);

        crossing_step(&crossing, button);
        crossing_print(&crossing);
        fake_tick_advance(1000u);
    }
    return 0;
}
