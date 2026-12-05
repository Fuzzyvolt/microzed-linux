/*
 * main_helpers.c - shared code for every exercise in the FreeRTOS kit.
 * See main_helpers.h for what each public function does.
 *
 * Why log_line() does not just call printf()
 * ------------------------------------------
 * 1. Interleaving. printf() is not one atomic action. It formats the text
 *    and pushes it out in pieces. If task A is half-way through a printf()
 *    when the tick interrupt makes task B run, and B also prints, the
 *    characters of the two lines can end up mixed:
 *        "LOW : cycle 3 sHIGH: woke up\ntarting work\n"
 *    On an MCU this is even more visible, because printf() usually ends in
 *    a UART driver that sends one character at a time. The cure is to let
 *    only one task print at a time: a mutex around the whole line.
 *
 * 2. A simulator detail. In the POSIX port every FreeRTOS task is a Linux
 *    thread, and the kernel can freeze a thread at any moment to run another
 *    one. glibc's printf() takes an internal lock on stdout. If a thread is
 *    frozen while it holds that lock, the next task that calls printf() can
 *    get stuck (the port's own source warns about this). So log_line()
 *    formats the text into a buffer with vsnprintf() (which does not touch
 *    stdout) and sends it with the write() system call (which takes no
 *    user-space lock). The FreeRTOS mutex still makes sure that only one
 *    task uses the shared buffer at a time and that lines come out whole.
 */

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "main_helpers.h"

/* ------------------------------------------------------------------------ */
/* Private data                                                              */
/* ------------------------------------------------------------------------ */

#define LOG_BUFFER_SIZE    256

/* One shared line buffer, protected by g_log_mutex. (A buffer on each
 * caller's stack would also work; a shared one is closer to what a small
 * MCU logger does to save RAM, and it shows why the mutex is needed.) */
static SemaphoreHandle_t g_log_mutex = NULL;
static char g_log_buffer[ LOG_BUFFER_SIZE ];

/* Simulated ISR registration. Written once by main() before the scheduler
 * starts, then only read by the tick hook. */
static simulated_isr_function_t g_isr_function = NULL;
static TickType_t g_isr_period_ticks = 0;

/* Only touched inside the tick hook. */
static TickType_t g_ticks_since_last_isr = 0;

/* Written by simulated ISRs, read by tasks. "volatile" tells the compiler
 * that the value can change behind the task's back, so it must really read
 * memory every time instead of keeping an old copy in a register. */
static volatile uint32_t g_yield_request_count = 0;

/* ------------------------------------------------------------------------ */
/* Low-level output                                                          */
/* ------------------------------------------------------------------------ */

/* Write all `length` bytes to a Linux file descriptor (1 = stdout,
 * 2 = stderr). write() may write fewer bytes than asked, or fail with EINTR
 * when the simulator's tick signal arrives in the middle of it, so we loop
 * until everything is out. */
static void write_all_bytes( int file_descriptor, const char * bytes, size_t length )
{
    size_t bytes_written_total = 0;

    while( bytes_written_total < length )
    {
        const char * next_bytes = bytes + bytes_written_total;
        size_t bytes_left = length - bytes_written_total;
        ssize_t result = write( file_descriptor, next_bytes, bytes_left );

        if( result > 0 )
        {
            bytes_written_total = bytes_written_total + ( size_t ) result;
        }
        else if( ( result < 0 ) && ( errno == EINTR ) )
        {
            /* Interrupted by the tick signal before anything was written.
             * Nothing is wrong: just try again. */
        }
        else
        {
            /* A real error (for example stdout was closed). There is no
             * better place to report it, so give up on this text. */
            return;
        }
    }
}

void write_raw_bytes( const char * bytes, size_t length )
{
    write_all_bytes( STDOUT_FILENO, bytes, length );
}

/* ------------------------------------------------------------------------ */
/* Logging                                                                   */
/* ------------------------------------------------------------------------ */

void helpers_init( void )
{
    g_log_mutex = xSemaphoreCreateMutex();
    configASSERT( g_log_mutex != NULL );
}

void log_line( const char * format, ... )
{
    /* Before vTaskStartScheduler() only main() is running, so there is
     * nobody to compete with and we must not use the mutex yet. After the
     * scheduler has started, tasks compete for the buffer and the terminal. */
    BaseType_t use_mutex = pdFALSE;

    if( xTaskGetSchedulerState() == taskSCHEDULER_RUNNING )
    {
        use_mutex = pdTRUE;
    }

    if( use_mutex == pdTRUE )
    {
        /* Wait as long as needed for the other task to finish its line. */
        xSemaphoreTake( g_log_mutex, portMAX_DELAY );
    }

    /* Read the tick count AFTER getting the mutex, so the numbers in the
     * output always go up from one line to the next. */
    TickType_t now = xTaskGetTickCount();

    /* Step 1: the "[  1234] " prefix. */
    int prefix_length = snprintf( g_log_buffer, LOG_BUFFER_SIZE, "[%6lu] ",
                                  ( unsigned long ) now );

    if( prefix_length < 0 )
    {
        prefix_length = 0;
    }

    size_t used = ( size_t ) prefix_length;

    /* Step 2: the caller's message. vsnprintf() needs room for its
     * terminating zero; we also keep one byte for the '\n' we add. */
    size_t room_for_message = LOG_BUFFER_SIZE - used - 1;

    va_list arguments;
    va_start( arguments, format );
    int message_length = vsnprintf( &g_log_buffer[ used ], room_for_message,
                                    format, arguments );
    va_end( arguments );

    /* vsnprintf() returns the length the message WOULD have had. If it was
     * too long it was cut, so count only what really fits. */
    size_t characters_stored = 0;

    if( message_length < 0 )
    {
        characters_stored = 0;
    }
    else if( ( size_t ) message_length > ( room_for_message - 1 ) )
    {
        characters_stored = room_for_message - 1;
    }
    else
    {
        characters_stored = ( size_t ) message_length;
    }

    used = used + characters_stored;

    /* Step 3: end of line, then send the whole line in one go. */
    g_log_buffer[ used ] = '\n';
    used = used + 1;

    write_all_bytes( STDOUT_FILENO, g_log_buffer, used );

    if( use_mutex == pdTRUE )
    {
        xSemaphoreGive( g_log_mutex );
    }
}

/* ------------------------------------------------------------------------ */
/* Pretend work                                                              */
/* ------------------------------------------------------------------------ */

void busy_wait_ticks( TickType_t ticks_to_wait )
{
    TickType_t start_tick = xTaskGetTickCount();
    TickType_t elapsed_ticks = 0;

    while( elapsed_ticks < ticks_to_wait )
    {
        TickType_t now = xTaskGetTickCount();

        /* Unsigned subtraction gives the right answer even when the tick
         * counter wraps around from its maximum value back to 0. */
        elapsed_ticks = now - start_tick;
    }
}

/* ------------------------------------------------------------------------ */
/* Simulated interrupts                                                      */
/* ------------------------------------------------------------------------ */

void simulated_isr_start( simulated_isr_function_t isr_function,
                          TickType_t period_ticks )
{
    /* Registering while the scheduler runs would race with the tick hook. */
    configASSERT( xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED );
    configASSERT( isr_function != NULL );
    configASSERT( period_ticks > 0 );

    g_isr_function = isr_function;
    g_isr_period_ticks = period_ticks;
    g_ticks_since_last_isr = 0;
}

void simulated_yield_from_isr( BaseType_t higher_priority_task_woken )
{
    if( higher_priority_task_woken != pdFALSE )
    {
        /* Only one "ISR" runs at a time (they all run inside the tick
         * handler), so a plain increment is safe here. */
        g_yield_request_count = g_yield_request_count + 1;
    }
    else
    {
        /* No task with a higher priority than the interrupted one was
         * woken: on a real MCU the ISR would return to the same task. */
    }
}

uint32_t simulated_yield_request_count( void )
{
    return g_yield_request_count;
}

/* ------------------------------------------------------------------------ */
/* FreeRTOS hook functions (called by the kernel, not by you)                */
/* ------------------------------------------------------------------------ */

/* Called by the kernel on every tick (configUSE_TICK_HOOK = 1).
 *
 * On this port the tick is a Linux signal (SIGALRM) that a timer thread
 * sends to the thread of the task that is running. The signal handler
 * (vPortSystemTickHandler in port.c) calls xTaskIncrementTick(), and that
 * calls this hook. So this code runs in the port's "interrupt" context:
 * all signals are blocked, the interrupted task is frozen, and only
 * ...FromISR() functions may be used. That is why we call the simulated
 * ISRs from here. */
void vApplicationTickHook( void )
{
    if( g_isr_function == NULL )
    {
        /* No simulated ISR registered in this exercise. */
        return;
    }

    g_ticks_since_last_isr = g_ticks_since_last_isr + 1;

    if( g_ticks_since_last_isr >= g_isr_period_ticks )
    {
        g_ticks_since_last_isr = 0;
        g_isr_function();
    }
}

/* Called over and over by the idle task when no other task is ready
 * (configUSE_IDLE_HOOK = 1). It must never block on a FreeRTOS object.
 * Here it sleeps the Linux thread for a moment, so the simulator does not
 * keep one CPU core at 100 %. The next tick signal wakes it up early anyway.
 * (The official Posix_GCC demo does the same thing.) */
void vApplicationIdleHook( void )
{
    usleep( 1000 );
}

/* Called if pvPortMalloc() cannot find enough free heap
 * (configUSE_MALLOC_FAILED_HOOK = 1). Usually means configTOTAL_HEAP_SIZE is
 * too small or a task/queue is created over and over in a loop. */
void vApplicationMallocFailedHook( void )
{
    const char message[] = "\nFreeRTOS heap is full: pvPortMalloc() failed\n";
    size_t message_length = sizeof( message ) - 1;

    write_all_bytes( STDERR_FILENO, message, message_length );
    vAssertCalled( __FILE__, __LINE__ );
}

#if ( configCHECK_FOR_STACK_OVERFLOW > 0 )

/* Only compiled if stack checking is switched on. (It is off in this kit:
 * it does not work on the POSIX port. On an MCU you want it on.) */
void vApplicationStackOverflowHook( TaskHandle_t task, char * task_name )
{
    ( void ) task;

    char message[ 80 ];
    int length = snprintf( message, sizeof( message ),
                           "\nStack overflow in task %s\n", task_name );

    if( length > 0 )
    {
        write_all_bytes( STDERR_FILENO, message, ( size_t ) length );
    }

    vAssertCalled( __FILE__, __LINE__ );
}

#endif /* configCHECK_FOR_STACK_OVERFLOW */

/* Called by configASSERT() when a check fails (see FreeRTOSConfig.h). */
void vAssertCalled( const char * file_name, unsigned long line_number )
{
    char message[ 300 ];
    int length = snprintf( message, sizeof( message ),
                           "\nASSERT FAILED in %s at line %lu\n",
                           file_name, line_number );

    if( length < 0 )
    {
        length = 0;
    }

    if( length > ( int ) sizeof( message ) - 1 )
    {
        length = ( int ) sizeof( message ) - 1;
    }

    write_all_bytes( STDERR_FILENO, message, ( size_t ) length );

    /* _exit() ends the process at once. We do not use exit(), because exit()
     * runs clean-up code (flushing stdio and so on) that could wait forever
     * for a lock held by another task's frozen thread. */
    _exit( EXIT_FAILURE );
}
