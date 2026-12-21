/*
 * Worked example for kata 05: a motor control register.
 * Read it with LESSON.md. Run it with: make example
 *
 * One 8-bit register, three settings (the chip is made up):
 *
 *   bit:   7   6   5   4   3   2   1   0
 *          -   [  SPEED  ]  -   -  DIR  ON
 *
 *   ON     1 = motor runs
 *   DIR    1 = backwards
 *   SPEED  0..7, three bits
 *   -      used by something else: must never change
 */
#include <stdint.h>
#include <stdio.h>

#define MOTOR_ON    (1u << 0)       /* 0000 0001 */
#define MOTOR_DIR   (1u << 1)       /* 0000 0010 */

static void print_binary(const char *what, uint32_t value)
{
    printf("%-28s", what);
    for (int bit = 7; bit >= 0; bit--) {
        printf("%u", (unsigned)((value >> bit) & 1u));
        if (bit == 4) {
            printf(" ");
        }
    }
    printf("\n");
}

int main(void)
{
    uint32_t motor = 0x88u;         /* 1000 1000: the two "-" bits that are 1 */
    uint32_t speed;

    print_binary("start", motor);

    /* ---- one bit at a time ---- */

    motor = motor | MOTOR_ON;       /* OR: this bit becomes 1, others stay */
    print_binary("set ON", motor);

    motor = motor | MOTOR_DIR;
    print_binary("set DIR", motor);

    print_binary("  the mask ~MOTOR_DIR", ~MOTOR_DIR);
    motor = motor & ~MOTOR_DIR;     /* AND NOT: this bit becomes 0 */
    print_binary("clear DIR", motor);

    if ((motor & MOTOR_ON) != 0u) { /* AND: keep one bit, is it 0? */
        printf("the motor is on\n");
    }

    /* ---- three bits at once: SPEED = 5, then SPEED = 2 ---- */

    motor = motor | (5u << 4);      /* 5 is 101; moved up 4 places: 0101 0000 */
    print_binary("SPEED = 5", motor);

    speed = (motor >> 4) & 7u;      /* move it down, keep three bits (7 = 111) */
    printf("speed reads back as %u\n", (unsigned)speed);

    print_binary("  WRONG: only OR in a 2", motor | (2u << 4));

    motor = motor & ~(7u << 4);     /* clear all three bits first... */
    print_binary("  SPEED cleared", motor);
    motor = motor | (2u << 4);      /* ...then put the 2 in */
    print_binary("SPEED = 2", motor);

    return 0;
}
