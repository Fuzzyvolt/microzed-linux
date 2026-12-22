/*
 * Worked example for kata 00: how full is the rain tank?
 * practice/visual/c-warm-up.html runs this program line by line
 * and explains it. Run it here with: make example
 */
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    int level;
    int max;
} tank_t;

volatile bool alarm = false;

void float_isr(void)
{
    alarm = true;
}

void tank_init(tank_t *t, int max)
{
    t->level = 0;
    t->max = max;
}

void tank_fill(tank_t *t, int add)
{
    t->level = t->level + add;
}

int total(const int *list, int n)
{
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum = sum + list[i];
    }
    return sum;
}

bool percent(const tank_t *t,
             int *out)
{
    if (t->max == 0) {
        return false;
    }
    *out = t->level * 100 / t->max;
    return true;
}

int main(void)
{
    int rain[3] = { 20, 30, 15 };
    tank_t roof;
    int litres = total(rain, 3);
    int full = 0;

    tank_init(&roof, 130);
    tank_fill(&roof, litres);
    if (percent(&roof, &full)) {
        printf("%d%% full\n", full);
    }

    float_isr();
    if (alarm) {
        printf("stop the pump\n");
    }
    return 0;
}
