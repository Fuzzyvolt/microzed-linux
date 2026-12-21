/*
 * The lesson's example (practice/visual/i2c.html): eight lamps on a port
 * expander, a small chip that gets one byte over I2C and puts its 8 bits
 * on 8 pins. It runs on your laptop, with the pretend chip in example.h:
 *
 *     make example
 */
#include <stdbool.h>
#include <stdio.h>
#include "example.h"

#define MAX 5

bool wait_for(uint32_t flag)
{
    for (int i = 0; i < MAX; i++) {
        if (I2C4->ISR & flag) {
            return true;
        }
    }
    return false;
}

bool set_lamps(uint32_t address,
               uint32_t lamps_on)
{
    I2C4->ICR = I2C_ICR_NACKCF;
    I2C4->ICR = I2C_ICR_STOPCF;

    uint32_t cr2 = address << 1;
    cr2 |= 1u << I2C_CR2_NBYTES_Pos;
    cr2 |= I2C_CR2_AUTOEND;
    cr2 |= I2C_CR2_START;
    I2C4->CR2 = cr2;

    if (!wait_for(I2C_ISR_TXIS)) {
        return false;
    }
    I2C4->TXDR = lamps_on;

    return wait_for(I2C_ISR_STOPF);
}

int main(void)
{
    if (set_lamps(0x26, 0x05)) {
        printf("0x26: lamps set\n");
    }
    if (!set_lamps(0x27, 0x05)) {
        printf("0x27: no answer\n");
    }
    return 0;
}
