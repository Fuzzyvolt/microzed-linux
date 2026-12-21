/*
 * Worked example for kata 01: a log of the last 4 temperatures.
 * practice/visual/ring-buffer.html runs this program line by line
 * and explains it. Run it here with: make example
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SIZE 4u

typedef struct {
    int temps[SIZE];
    uint32_t next;
    uint32_t count;
} log_t;

void log_init(log_t *log)
{
    log->next = 0;
    log->count = 0;
}

void log_add(log_t *log, int temp)
{
    log->temps[log->next] = temp;

    log->next = log->next + 1u;
    if (log->next == SIZE) {
        log->next = 0;
    }

    if (log->count < SIZE) {
        log->count++;
    }
}

bool log_average(const log_t *log,
                 int *out)
{
    if (log->count == 0) {
        return false;
    }

    int sum = 0;
    for (uint32_t i = 0;
         i < log->count; i++) {
        sum = sum + log->temps[i];
    }
    *out = sum / (int)log->count;
    return true;
}

int main(void)
{
    log_t room;
    int avg = 0;

    log_init(&room);
    log_add(&room, 20);
    log_add(&room, 22);
    log_add(&room, 24);
    log_add(&room, 26);
    log_add(&room, 30);

    if (log_average(&room, &avg)) {
        printf("average %d\n", avg);
    }
    return 0;
}
