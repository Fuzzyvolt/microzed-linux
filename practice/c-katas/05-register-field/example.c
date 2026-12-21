/*
 * Worked example for kata 05: a motor register.
 * practice/visual/register-field.html runs this program line by
 * line and explains it. Run it here with: make example
 *
 *   bit:   7   6   5   4   3   2   1   0
 *          -   [  SPEED  ]  -   -  DIR  ON
 */
#include <stdint.h>
#include <stdio.h>

#define ON  (1u << 0)
#define DIR (1u << 1)

void set_speed(uint32_t *reg,
               uint32_t speed)
{
    uint32_t v = *reg;
    v = v & ~(7u << 4);
    v = v | (speed << 4);
    *reg = v;
}

uint32_t get_speed(uint32_t reg)
{
    return (reg >> 4) & 7u;
}

int main(void)
{
    uint32_t motor = 0x88u;

    motor = motor | ON;
    motor = motor | DIR;
    motor = motor & ~DIR;

    set_speed(&motor, 5u);
    set_speed(&motor, 2u);

    if ((motor & ON) != 0u) {
        unsigned s;
        s = get_speed(motor);
        printf("speed %u\n", s);
    }
    return 0;
}
