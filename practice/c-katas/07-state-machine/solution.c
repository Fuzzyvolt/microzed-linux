/*
 * Kata 07 - non-blocking state machine. Model solution.
 */
#include "fake_hal.h"
#include "sample_cycle.h"

static void enter_state(sample_cycle_t *sm, sm_state_t new_state)
{
    sm->state = new_state;
    sm->entered_ms = HAL_GetTick();
}

static uint32_t time_in_state(const sample_cycle_t *sm)
{
    uint32_t now = HAL_GetTick();
    uint32_t elapsed = now - sm->entered_ms;    /* wrap-safe */

    return elapsed;
}

static void step_idle(sample_cycle_t *sm, const sm_inputs_t *in)
{
    if (in->start) {
        enter_state(sm, STATE_PURGE);
    }
}

static void step_purge(sample_cycle_t *sm, const sm_inputs_t *in)
{
    if (in->abort) {
        enter_state(sm, STATE_IDLE);
    } else if (time_in_state(sm) >= PURGE_TIME_MS) {
        enter_state(sm, STATE_MEASURE);
    }
}

static void step_measure(sample_cycle_t *sm, const sm_inputs_t *in)
{
    if (in->abort) {
        enter_state(sm, STATE_IDLE);
    } else if (in->sensor_ready) {
        sm->cycles_done = sm->cycles_done + 1u;
        enter_state(sm, STATE_IDLE);
    } else if (time_in_state(sm) >= MEASURE_TIMEOUT_MS) {
        enter_state(sm, STATE_FAULT);
    }
}

static void step_fault(sample_cycle_t *sm, const sm_inputs_t *in)
{
    if (in->reset) {
        enter_state(sm, STATE_IDLE);
    }
}

/* Moore machine: outputs come from the state alone. */
static void set_outputs(const sample_cycle_t *sm, sm_outputs_t *out)
{
    out->pump = false;
    out->valve = false;
    out->fault_led = false;

    switch (sm->state) {
    case STATE_PURGE:
        out->pump = true;
        break;
    case STATE_MEASURE:
        out->valve = true;
        break;
    case STATE_FAULT:
        out->fault_led = true;
        break;
    case STATE_IDLE:
    default:
        break;              /* everything off */
    }
}

void sm_init(sample_cycle_t *sm)
{
    sm->cycles_done = 0u;
    enter_state(sm, STATE_IDLE);
}

void sm_step(sample_cycle_t *sm, const sm_inputs_t *in, sm_outputs_t *out)
{
    switch (sm->state) {
    case STATE_IDLE:
        step_idle(sm, in);
        break;
    case STATE_PURGE:
        step_purge(sm, in);
        break;
    case STATE_MEASURE:
        step_measure(sm, in);
        break;
    case STATE_FAULT:
        step_fault(sm, in);
        break;
    default:
        /* Corrupted state value: go somewhere safe. */
        enter_state(sm, STATE_FAULT);
        break;
    }

    set_outputs(sm, out);
}
