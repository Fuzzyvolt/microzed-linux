/*
 * Kata 07 - non-blocking state machine. Your code goes here.
 * Read sample_cycle.h (the diagram and the output table) and README.md.
 *
 * Suggested shape (small functions, one job each):
 *   enter_state()     change state AND remember the tick (never one without the other)
 *   step_idle()       |
 *   step_purge()      |  one function per state: look at inputs/time,
 *   step_measure()    |  call enter_state() if a transition is due
 *   step_fault()      |
 *   set_outputs()     pump/valve/fault_led from the state only
 *   sm_step()         switch on the state, then set_outputs()
 */
#include "fake_hal.h"
#include "sample_cycle.h"

/* Change state and remember when it happened. */
static void enter_state(sample_cycle_t *sm, sm_state_t new_state)
{
    /* TODO */
    (void)sm;
    (void)new_state;
}

/* How long we have been in the current state, in ms (wrap-safe). */
static uint32_t time_in_state(const sample_cycle_t *sm)
{
    /* TODO */
    (void)sm;
    return 0;
}

void sm_init(sample_cycle_t *sm)
{
    /* TODO: IDLE, cycles_done = 0 (and entered_ms = now) */
    (void)sm;
    (void)enter_state;     /* remove these two lines once the helpers are used */
    (void)time_in_state;
}

void sm_step(sample_cycle_t *sm, const sm_inputs_t *in, sm_outputs_t *out)
{
    /* TODO:
     *   switch (sm->state) { case STATE_IDLE: ... }  one transition at most
     *   then set out->pump, out->valve, out->fault_led from the (new) state
     */
    (void)sm;
    (void)in;
    (void)out;
}
