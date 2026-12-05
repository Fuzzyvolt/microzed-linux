/*
 * Tests for kata 07 - state machine. Do not edit; fix exercise.c instead.
 *
 * Each step() call below sets the fake clock, sets the inputs, calls sm_step
 * once and checks the state and the three outputs.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "fake_hal.h"
#include "sample_cycle.h"

static const char *state_name(sm_state_t state)
{
    switch (state) {
    case STATE_IDLE:    return "IDLE";
    case STATE_PURGE:   return "PURGE";
    case STATE_MEASURE: return "MEASURE";
    case STATE_FAULT:   return "FAULT";
    default:            return "???";
    }
}

/* No inputs active. */
static sm_inputs_t no_inputs(void)
{
    sm_inputs_t in;

    memset(&in, 0, sizeof(in));
    return in;
}

/*
 * Run one step at tick 'ms' and check the resulting state and outputs.
 * Prints e.g. "t=2000 start: state" -> expected 2 (MEASURE), got 1 (PURGE)
 */
static void step(sample_cycle_t *sm, uint32_t ms, sm_inputs_t in, const char *what,
                 sm_state_t expected_state)
{
    sm_outputs_t out;
    char name[160];
    bool expected_pump = (expected_state == STATE_PURGE);
    bool expected_valve = (expected_state == STATE_MEASURE);
    bool expected_fault = (expected_state == STATE_FAULT);

    fake_tick_set(ms);
    out.pump = !expected_pump;          /* garbage, so "forgot to set it" shows up */
    out.valve = !expected_valve;
    out.fault_led = !expected_fault;
    sm_step(sm, &in, &out);

    snprintf(name, sizeof(name), "t=%u %s: state should be %s (got %s)",
             (unsigned int)ms, what, state_name(expected_state), state_name(sm->state));
    check_int(name, (long)expected_state, (long)sm->state);

    if (out.pump != expected_pump || out.valve != expected_valve || out.fault_led != expected_fault) {
        snprintf(name, sizeof(name),
                 "t=%u %s: outputs in %s should be pump=%d valve=%d fault=%d, got pump=%d valve=%d fault=%d",
                 (unsigned int)ms, what, state_name(expected_state),
                 (int)expected_pump, (int)expected_valve, (int)expected_fault,
                 (int)out.pump, (int)out.valve, (int)out.fault_led);
        check_true(name, false);
    }
}

static void test_normal_cycle(void)
{
    sample_cycle_t sm;
    sm_inputs_t in;

    check_section("normal cycle: IDLE -> PURGE (2 s) -> MEASURE -> sensor_ready -> IDLE");
    fake_tick_set(10000);
    sm_init(&sm);
    check_int("sm_init: state IDLE", STATE_IDLE, (long)sm.state);
    check_int("sm_init: cycles_done 0", 0, (long)sm.cycles_done);

    step(&sm, 10000, no_inputs(), "no input", STATE_IDLE);

    in = no_inputs();
    in.start = true;
    step(&sm, 10100, in, "start", STATE_PURGE);

    step(&sm, 12099, no_inputs(), "1999 ms of purge", STATE_PURGE);
    step(&sm, 12100, no_inputs(), "2000 ms of purge", STATE_MEASURE);
    step(&sm, 15000, no_inputs(), "measuring", STATE_MEASURE);

    in = no_inputs();
    in.sensor_ready = true;
    step(&sm, 15100, in, "sensor_ready", STATE_IDLE);
    check_int("cycles_done after one cycle", 1, (long)sm.cycles_done);
}

static void test_inputs_ignored_in_wrong_state(void)
{
    sample_cycle_t sm;
    sm_inputs_t in;

    check_section("inputs that do not apply to the current state are ignored");
    fake_tick_set(0);
    sm_init(&sm);

    in = no_inputs();
    in.sensor_ready = true;
    in.reset = true;
    in.abort = true;
    step(&sm, 10, in, "sensor_ready+reset+abort in IDLE", STATE_IDLE);

    in = no_inputs();
    in.start = true;
    step(&sm, 20, in, "start", STATE_PURGE);
    step(&sm, 30, in, "start still held during PURGE (no restart of the timer)", STATE_PURGE);
    step(&sm, 2020, in, "2000 ms after entering PURGE, start still held", STATE_MEASURE);

    in = no_inputs();
    in.sensor_ready = true;
    check_int("cycles_done before", 0, (long)sm.cycles_done);
    step(&sm, 2030, in, "sensor_ready", STATE_IDLE);
    check_int("cycles_done counts it once", 1, (long)sm.cycles_done);
    step(&sm, 2040, in, "sensor_ready still high in IDLE: not counted again", STATE_IDLE);
    check_int("cycles_done still 1", 1, (long)sm.cycles_done);
}

static void test_abort(void)
{
    sample_cycle_t sm;
    sm_inputs_t in;

    check_section("abort from PURGE and from MEASURE");
    fake_tick_set(0);
    sm_init(&sm);

    in = no_inputs();
    in.start = true;
    step(&sm, 0, in, "start", STATE_PURGE);
    in = no_inputs();
    in.abort = true;
    step(&sm, 500, in, "abort during PURGE", STATE_IDLE);

    in = no_inputs();
    in.start = true;
    step(&sm, 1000, in, "start again", STATE_PURGE);
    step(&sm, 3000, no_inputs(), "purge done", STATE_MEASURE);
    in = no_inputs();
    in.abort = true;
    in.sensor_ready = true;
    step(&sm, 3500, in, "abort AND sensor_ready together: abort wins", STATE_IDLE);
    check_int("aborted cycle is not counted", 0, (long)sm.cycles_done);
}

static void test_timeout_and_reset(void)
{
    sample_cycle_t sm;
    sm_inputs_t in;

    check_section("MEASURE timeout -> FAULT, abort ignored, reset -> IDLE");
    fake_tick_set(0);
    sm_init(&sm);

    in = no_inputs();
    in.start = true;
    step(&sm, 0, in, "start", STATE_PURGE);
    step(&sm, 2000, no_inputs(), "purge done", STATE_MEASURE);
    step(&sm, 6999, no_inputs(), "4999 ms measuring", STATE_MEASURE);
    step(&sm, 7000, no_inputs(), "5000 ms without sensor_ready", STATE_FAULT);

    in = no_inputs();
    in.abort = true;
    in.start = true;
    step(&sm, 8000, in, "abort+start in FAULT do nothing", STATE_FAULT);

    in = no_inputs();
    in.reset = true;
    step(&sm, 9000, in, "reset", STATE_IDLE);
}

static void test_wrap(void)
{
    sample_cycle_t sm;
    sm_inputs_t in;

    check_section("timing across the tick wrap (start 16 ms before 0xFFFFFFFF)");
    fake_tick_set(0xFFFFFFF0u);
    sm_init(&sm);

    in = no_inputs();
    in.start = true;
    step(&sm, 0xFFFFFFF0u, in, "start", STATE_PURGE);
    step(&sm, 0xFFFFFFFFu, no_inputs(), "15 ms of purge", STATE_PURGE);
    step(&sm, 0x00000005u, no_inputs(), "21 ms of purge, after the wrap", STATE_PURGE);
    step(&sm, 0x000007BFu, no_inputs(), "1999 ms of purge", STATE_PURGE);
    step(&sm, 0x000007C0u, no_inputs(), "2000 ms of purge", STATE_MEASURE);
}

int main(void)
{
    printf("Kata 07 - non-blocking state machine\n");
    test_normal_cycle();
    test_inputs_ignored_in_wrong_state();
    test_abort();
    test_timeout_and_reset();
    test_wrap();
    return check_summary();
}
