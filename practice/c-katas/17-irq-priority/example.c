/*
 * The worked example of practice/visual/irq-priority.html: two interrupts of an
 * electric bike. Run it with: make example
 * The page shows this file exactly, so change both together.
 */
#include <stdio.h>
#include "example.h"

#define LIMIT 5u

void BRAKE_IRQHandler(void)
{
    printf("  brake: motor off\n");
}

void RADIO_IRQHandler(void)
{
    printf("radio: start\n");
    irq_arrives(BRAKE_IRQn);
    printf("radio: done\n");
}

int main(void)
{
    NVIC_SetPriority(BRAKE_IRQn, 1);
    NVIC_SetPriority(RADIO_IRQn, 6);
    NVIC_EnableIRQ(BRAKE_IRQn);
    NVIC_EnableIRQ(RADIO_IRQn);

    irq_arrives(RADIO_IRQn);

    __set_BASEPRI(LIMIT << 4);
    irq_arrives(RADIO_IRQn);
    irq_arrives(BRAKE_IRQn);
    printf("main: limit off\n");
    __set_BASEPRI(0);
    return 0;
}
