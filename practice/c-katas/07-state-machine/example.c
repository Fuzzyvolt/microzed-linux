/*
 * Worked example for kata 07: a pedestrian crossing.
 * practice/visual/state-machine.html runs this program line by
 * line and explains it. Run it here with: make example
 *
 *           button             5 s          3 s
 *   CARS_GO ------> CARS_STOP -----> WALK -----> CARS_GO
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define STOP_MS 5000u
#define WALK_MS 3000u

typedef enum {
    CARS_GO, CARS_STOP, WALK
} state_t;

typedef struct {
    state_t state;
    uint32_t since;
    bool sign;
} crossing_t;

void step(crossing_t *c,
          bool button, uint32_t now)
{
    uint32_t time = now - c->since;

    switch (c->state) {
    case CARS_GO:
        if (button) {
            c->state = CARS_STOP;
            c->since = now;
        }
        break;
    case CARS_STOP:
        if (time >= STOP_MS) {
            c->state = WALK;
            c->since = now;
        }
        break;
    case WALK:
        if (time >= WALK_MS) {
            c->state = CARS_GO;
            c->since = now;
        }
        break;
    default:
        c->state = CARS_STOP;
        c->since = now;
        break;
    }
    c->sign = (c->state == WALK);
}

int main(void)
{
    crossing_t road = {0};

    step(&road, true, 2000);
    step(&road, true, 4000);
    step(&road, false, 7000);
    step(&road, false, 9000);
    printf("sign %d\n", road.sign);
    step(&road, false, 10000);
    return 0;
}
