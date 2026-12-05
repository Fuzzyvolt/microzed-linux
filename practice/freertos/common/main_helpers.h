/*
 * main_helpers.h - shared code for every exercise in the FreeRTOS kit.
 *
 * What is in here:
 *   - helpers_init()          call once at the start of main()
 *   - log_line()              printf-like logging with the tick count in front
 *   - write_raw_bytes()       send bytes straight to the terminal (no stdio)
 *   - busy_wait_ticks()       burn CPU time, to pretend a task is "working"
 *   - simulated_isr_start()   run one of your functions as a periodic "ISR"
 *   - simulated_yield_from_isr()   stand-in for portYIELD_FROM_ISR()
 *
 * The FreeRTOS hook functions (tick hook, idle hook, malloc-failed hook,
 * assert handler) are also in main_helpers.c. You do not call those; the
 * kernel does.
 */

#ifndef MAIN_HELPERS_H
#define MAIN_HELPERS_H

#include <stddef.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

/* Create the logging mutex. Call this once in main(), BEFORE you create any
 * task and BEFORE vTaskStartScheduler(). */
void helpers_init( void );

/* Print one line, like printf(), with the tick count in front and a newline
 * added at the end. Example:
 *     log_line( "sample %lu = %u", ( unsigned long ) number, value );
 * prints
 *     [  1234] sample 7 = 2048
 *
 * Safe to call from several tasks at once: a mutex makes sure one whole line
 * is printed before the next one starts.
 * NEVER call it from an ISR (it may block on the mutex, and ISRs must not
 * block).
 *
 * The __attribute__ line asks gcc to check the format string against the
 * arguments, exactly like it does for printf(). It catches mistakes such as
 * printing a TickType_t with %d. */
void log_line( const char * format, ... ) __attribute__( ( format( printf, 1, 2 ) ) );

/* Write bytes straight to the terminal with the Linux write() system call.
 * No stdio, no lock, no buffering: every call is visible immediately.
 * Exercise 03 uses it to model a UART data register. */
void write_raw_bytes( const char * bytes, size_t length );

/* Spin (keep the CPU busy) until `ticks_to_wait` ticks have passed.
 * Use it to pretend a task is doing real work (a calculation, a slow flash
 * write...). Unlike vTaskDelay(), the task does NOT block: lower-priority
 * tasks cannot run while it spins.
 * Note: it measures elapsed time, not CPU time. If a higher-priority task
 * preempts the spinning task, that time still counts. */
void busy_wait_ticks( TickType_t ticks_to_wait );

/* ------------------------------------------------------------------------ */
/* Simulated interrupts                                                      */
/* ------------------------------------------------------------------------ */

/* A simulated ISR is a plain function with no parameters and no return
 * value, just like a real interrupt handler. */
typedef void ( * simulated_isr_function_t )( void );

/* Ask the tick interrupt to call `isr_function` every `period_ticks` ticks.
 * Call it from main() before vTaskStartScheduler(). Only one simulated ISR
 * can be registered.
 *
 * Inside isr_function you are in INTERRUPT context (the port's tick signal
 * handler), so the rules of a real ISR apply:
 *   - only call FreeRTOS functions whose name ends in FromISR
 *   - never block, never call log_line() or printf()
 *   - keep it short */
void simulated_isr_start( simulated_isr_function_t isr_function,
                          TickType_t period_ticks );

/* Simulator stand-in for portYIELD_FROM_ISR( higher_priority_task_woken ).
 *
 * On a Cortex-M the last line of an ISR is
 *     portYIELD_FROM_ISR( higher_priority_task_woken );
 * which pends a context switch so the woken task runs as soon as the ISR
 * returns.
 *
 * In this kit the simulated ISR runs inside the kernel's tick handler. The
 * tick handler already switches to the woken task when the tick hook
 * returns, so calling the port's real portYIELD_FROM_ISR() here would
 * switch threads in the middle of the tick handler. This function therefore
 * only COUNTS the requests (so you can see them) and does not switch.
 * Read README.md, "How the ISR is simulated", for the full story. */
void simulated_yield_from_isr( BaseType_t higher_priority_task_woken );

/* How many times a simulated ISR asked for a context switch so far. */
uint32_t simulated_yield_request_count( void );

#endif /* MAIN_HELPERS_H */
