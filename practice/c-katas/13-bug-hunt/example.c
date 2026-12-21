/*
 * Worked example for kata 13: a sensor with an alarm, and ONE bug.
 * practice/visual/bug-hunt.html finds it with gdb and explains every
 * line. Don't search for it by reading. Run it here with: make example
 */
#include <stdio.h>

typedef struct {
    int samples[4];
    int limit;
} sensor_t;

void clear_samples(sensor_t *s)
{
    for (int i = 0; i <= 4; i++) {
        s->samples[i] = 0;
    }
}

int find_max(const sensor_t *s)
{
    int max = s->samples[0];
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
    int max;

    sensor.limit = 100;
    clear_samples(&sensor);
    sensor.samples[0] = 20;
    sensor.samples[1] = 35;

    max = find_max(&sensor);
    printf("max %d\n", max);
    if (max > sensor.limit) {
        printf("ALARM!\n");
    } else {
        printf("all good\n");
    }
    return 0;
}
