/*
 * sample_cycle.h - a non-blocking state machine for one gas sampling cycle
 * (the kind of sequence a DGA monitor runs: purge the line, then measure).
 * Do not change this file; write exercise.c.
 *
 *            start             2000 ms               5000 ms, no sensor_ready
 *   IDLE  ----------->  PURGE  ---------->  MEASURE  -------------------------->  FAULT
 *    ^ ^                  |                  |    |                                 |
 *    | |      abort       |                  |    |  sensor_ready (cycles_done + 1) |
 *    | +------------------+                  |    +---------------> IDLE            |
 *    |        abort                          |                                      |
 *    +---------------------------------------+                                      |
 *    |                                 reset                                        |
 *    +------------------------------------------------------------------------------+
 *
 *   Transition table (anything not listed: stay in the same state)
 *     state     condition                         next state
 *     IDLE      start                             PURGE
 *     PURGE     abort                             IDLE
 *     PURGE     2000 ms since entering PURGE      MEASURE
 *     MEASURE   abort                             IDLE
 *     MEASURE   sensor_ready                      IDLE, and cycles_done + 1
 *     MEASURE   5000 ms since entering MEASURE    FAULT
 *     FAULT     reset                             IDLE   (abort does nothing here)
 *
 *   Outputs depend only on the state (a "Moore" machine):
 *                pump   valve  fault_led
 *     IDLE       off    off    off
 *     PURGE      on     off    off
 *     MEASURE    off    on     off
 *     FAULT      off    off    on
 *
 * sm_step() is called again and again from the main loop. It must never wait:
 * no while loops on inputs, no delays. It looks at the inputs and the clock,
 * changes state at most once, sets the outputs, and returns.
 *
 * Time comes from HAL_GetTick() (fake_hal.h, same as kata 06). Remember the
 * tick when you ENTER a state; elapsed = now - entered_ms (wrap-safe).
 * If several inputs are true at once, abort wins over everything else, then
 * sensor_ready, then the timeout.
 */
#ifndef SAMPLE_CYCLE_H
#define SAMPLE_CYCLE_H

#include <stdbool.h>
#include <stdint.h>

#define PURGE_TIME_MS       2000u
#define MEASURE_TIMEOUT_MS  5000u

typedef enum {
    STATE_IDLE = 0,
    STATE_PURGE = 1,
    STATE_MEASURE = 2,
    STATE_FAULT = 3
} sm_state_t;

typedef struct {
    bool start;          /* request a cycle (only looked at in IDLE)   */
    bool abort;          /* stop now, back to IDLE (PURGE and MEASURE) */
    bool sensor_ready;   /* the measurement is done (only in MEASURE)  */
    bool reset;          /* clear a fault (only in FAULT)              */
} sm_inputs_t;

typedef struct {
    bool pump;
    bool valve;
    bool fault_led;
} sm_outputs_t;

typedef struct {
    sm_state_t state;
    uint32_t entered_ms;     /* HAL_GetTick() when the current state was entered */
    uint32_t cycles_done;    /* completed measurements */
} sample_cycle_t;

/* Start in IDLE, cycles_done = 0. */
void sm_init(sample_cycle_t *sm);

/* One non-blocking step: maybe change state, then set *out from the state. */
void sm_step(sample_cycle_t *sm, const sm_inputs_t *in, sm_outputs_t *out);

#endif /* SAMPLE_CYCLE_H */
