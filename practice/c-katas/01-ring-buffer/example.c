/*
 * Worked example for kata 01: the last 4 temperatures.
 * Read it with LESSON.md. Run it with: make example
 *
 * A new reading always goes in. When the array is full, the new reading
 * replaces the OLDEST one. (Your kata has a different rule: when it is
 * full, it refuses the new byte.)
 */
#include <stdint.h>
#include <stdio.h>

#define HISTORY_SIZE 4u

typedef struct {
    int32_t readings[HISTORY_SIZE];
    uint32_t next;      /* index of the slot the next reading goes into */
    uint32_t count;     /* how many slots hold a real reading, 0..4 */
} history_t;

static void history_init(history_t *h)
{
    h->next = 0;
    h->count = 0;
}

static void history_add(history_t *h, int32_t reading)
{
    h->readings[h->next] = reading;     /* 1. store the data */

    h->next = h->next + 1u;             /* 2. move to the next slot */
    if (h->next == HISTORY_SIZE) {      /*    past the end? back to 0 */
        h->next = 0;
    }

    if (h->count < HISTORY_SIZE) {      /* 3. after 4 readings it stays 4 */
        h->count = h->count + 1u;
    }
}

/* Put the average in *out. Returns 0 if it worked, -1 if there is no data. */
static int history_average(const history_t *h, int32_t *out)
{
    int32_t sum = 0;

    if (h->count == 0u) {
        return -1;                      /* nothing to average: leave *out alone */
    }
    for (uint32_t i = 0; i < h->count; i++) {
        sum = sum + h->readings[i];
    }
    *out = sum / (int32_t)h->count;
    return 0;
}

static void history_print(const history_t *h)
{
    for (uint32_t i = 0; i < HISTORY_SIZE; i++) {
        if (i < h->count) {
            printf("[%3d]", (int)h->readings[i]);
        } else {
            printf("[ - ]");
        }
    }
    printf("   next = %u  count = %u", (unsigned)h->next, (unsigned)h->count);
}

int main(void)
{
    const int32_t samples[] = { 20, 22, 24, 26, 30, 32 };
    history_t history;
    int32_t average = 0;

    history_init(&history);
    printf("start:   ");
    history_print(&history);
    printf("\n");

    if (history_average(&history, &average) != 0) {
        printf("average: no data yet\n");
    }

    for (uint32_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        history_add(&history, samples[i]);
        printf("add %d:  ", (int)samples[i]);
        history_print(&history);
        if (history_average(&history, &average) == 0) {
            printf("  average = %d", (int)average);
        }
        printf("\n");
    }
    return 0;
}
