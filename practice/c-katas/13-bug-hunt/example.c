/*
 * Worked example for kata 13: find a bug with gdb.
 * Read it with LESSON.md. Run it with: make example
 *
 * This program has ONE bug. Don't look for it by reading: LESSON.md shows
 * how to let gdb find it.
 */
#include <stdint.h>
#include <stdio.h>

typedef struct {
    int32_t samples[4];
    int32_t limit;          /* alarm above this value */
} sensor_t;

static void sensor_clear(sensor_t *s)
{
    for (int i = 0; i <= 4; i++) {
        s->samples[i] = 0;
    }
}

static int32_t sensor_max(const sensor_t *s)
{
    int32_t max = s->samples[0];

    for (int i = 1; i < 4; i++) {
        if (s->samples[i] > max) {
            max = s->samples[i];
        }
    }
    return max;
}

int main(void)
{
    sensor_t sensor;

    sensor.limit = 100;
    sensor_clear(&sensor);
    sensor.samples[0] = 20;
    sensor.samples[1] = 35;

    printf("max = %d, limit = %d\n", (int)sensor_max(&sensor), (int)sensor.limit);
    if (sensor_max(&sensor) > sensor.limit) {
        printf("ALARM! (but 35 is far below 100...)\n");
    } else {
        printf("all good\n");
    }
    return 0;
}
