/*
 * Kata 07 - non-blocking state machine. Your code goes here.
 * Read sample_cycle.h (the diagram and the output table) and README.md.
 *
 * Stuck? Hints for each function: practice/visual/state-machine.html, "Your turn".
 */
#include "fake_hal.h"
#include "sample_cycle.h"

/* Change state and remember when it happened. */
static void enter_state(sample_cycle_t *sm, sm_state_t new_state)
{
    /* TODO: change the state. What else must always change with it? */
    (void)sm;
    (void)new_state;
}

/* How long we have been in the current state, in ms (wrap-safe). */
static uint32_t time_in_state(const sample_cycle_t *sm)
{
    /* TODO: ms since the current state was entered (wrap-safe). */
    (void)sm;
    return 0;
}

void sm_init(sample_cycle_t *sm)
{
    /* TODO: IDLE, no cycles done. */
    (void)sm;
    (void)enter_state;     /* remove these two lines once the helpers are used */
    (void)time_in_state;
}

void sm_step(sample_cycle_t *sm, const sm_inputs_t *in, sm_outputs_t *out)
{
    /* TODO: one step: at most one transition (the table in sample_cycle.h),
     *       then all three outputs from the state you end up in. */
    (void)sm;
    (void)in;
    (void)out;
}
