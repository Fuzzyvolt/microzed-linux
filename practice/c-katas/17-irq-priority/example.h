/*
 * The pretend chip for example.c. Given: you don't need to read this.
 * (It holds the rules that you'll write yourself in the kata.)
 *
 * The names are ARM's. irq_arrives() plays the hardware: it says "now!" for one
 * interrupt. The handler runs at once if it may. Otherwise it waits, and runs
 * as soon as nothing holds it back any more, like on the real chip.
 */
#ifndef EXAMPLE_H
#define EXAMPLE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { BRAKE_IRQn, RADIO_IRQn, CHIP_IRQS } IRQn_Type;

void BRAKE_IRQHandler(void);
void RADIO_IRQHandler(void);

static uint8_t chip_prio[CHIP_IRQS];        /* 0 after a reset: the most urgent */
static bool chip_on[CHIP_IRQS], chip_waits[CHIP_IRQS];
static uint32_t chip_running = 0x100;       /* less urgent than everything: main */
static uint32_t chip_basepri;

static void chip_look(void)
{
    static void (*const handler[CHIP_IRQS])(void) = { BRAKE_IRQHandler, RADIO_IRQHandler };

    for (;;) {
        int best = -1;
        for (int i = 0; i < CHIP_IRQS; i++) {
            bool held = chip_prio[i] >= chip_running || (chip_basepri != 0u && chip_prio[i] >= chip_basepri);
            if (chip_on[i] && chip_waits[i] && !held && (best < 0 || chip_prio[i] < chip_prio[best])) {
                best = i;
            }
        }
        if (best < 0) {
            return;
        }
        uint32_t before = chip_running;
        chip_running = chip_prio[best];
        chip_waits[best] = false;
        handler[best]();
        chip_running = before;
    }
}

static void NVIC_SetPriority(IRQn_Type irq, uint32_t prio) { chip_prio[irq] = (uint8_t)(prio << 4); }
static void NVIC_EnableIRQ(IRQn_Type irq) { chip_on[irq] = true; chip_look(); }
static void __set_BASEPRI(uint32_t value) { chip_basepri = value; chip_look(); }
static void irq_arrives(IRQn_Type irq) { chip_waits[irq] = true; chip_look(); }

#endif /* EXAMPLE_H */
