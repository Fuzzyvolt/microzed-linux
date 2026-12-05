/*
 * FreeRTOSConfig.h for the FreeRTOS practice kit.
 *
 * Target: the FreeRTOS POSIX/Linux simulator port
 *         (FreeRTOS-Kernel/portable/ThirdParty/GCC/Posix), kernel V11.3.3.
 *
 * Every FreeRTOS project has exactly one of these files. The kernel source
 * includes it (through FreeRTOS.h) and uses the values below to decide which
 * features to compile in and how big things are. On a real board you would
 * write the same file, but a few values (marked "MCU:") would be different.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ------------------------------------------------------------------------ */
/* Scheduler                                                                 */
/* ------------------------------------------------------------------------ */

/* 1 = preemptive: when a higher-priority task becomes ready (because its
 * delay ended, or an ISR gave it data), the kernel switches to it right away.
 * 0 = cooperative: a task only loses the CPU when it blocks or yields. */
#define configUSE_PREEMPTION                       1

/* 1 = tasks of the SAME priority take turns, one tick each ("round robin"). */
#define configUSE_TIME_SLICING                     1

/* 0 = use the generic C code to find the highest-priority ready task.
 * MCU: on Cortex-M you can set 1 to use the CLZ instruction instead. */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION    0

/* The tick is the kernel's heartbeat. 1000 Hz = one tick per millisecond,
 * so in this kit "tick count" and "milliseconds" are the same number.
 * Always convert times with pdMS_TO_TICKS(ms) anyway, so the code stays
 * correct if someone changes this to 100 Hz. */
#define configTICK_RATE_HZ                         1000

/* Priorities go from 0 (the idle task) to configMAX_PRIORITIES - 1.
 * Five levels are plenty for these exercises. Every level costs a little
 * RAM (one ready list per level), so do not make it bigger than needed. */
#define configMAX_PRIORITIES                       5

/* Stack size of the idle task, in WORDS (StackType_t), not bytes.
 * Simulator note: on this port each task is a Linux thread with its own
 * Linux stack, so this number is mostly bookkeeping here. On an MCU it is
 * real RAM and must be measured (uxTaskGetStackHighWaterMark). */
#define configMINIMAL_STACK_SIZE                   1024

/* Longest task name, including the terminating zero. */
#define configMAX_TASK_NAME_LEN                    16

/* Width of TickType_t that the kernel should assume. 32 bits is what the
 * official Posix_GCC demo uses too (through the older configUSE_16_BIT_TICKS
 * setting). Do not define configUSE_16_BIT_TICKS as well: V11 rejects that. */
#define configTICK_TYPE_WIDTH_IN_BITS              TICK_TYPE_WIDTH_32_BITS

/* The idle task gives up the CPU early if a user task at priority 0 is ready. */
#define configIDLE_SHOULD_YIELD                    1

/* ------------------------------------------------------------------------ */
/* Memory                                                                    */
/* ------------------------------------------------------------------------ */

/* Tasks, queues, mutexes... are allocated from the FreeRTOS heap with
 * pvPortMalloc(). The Makefile builds heap_4.c, which carves them out of one
 * static array of this size (like on an MCU). */
#define configSUPPORT_DYNAMIC_ALLOCATION           1
#define configSUPPORT_STATIC_ALLOCATION            0
#define configTOTAL_HEAP_SIZE                      ( ( size_t ) ( 512 * 1024 ) )

/* ------------------------------------------------------------------------ */
/* Kernel features used by the exercises                                     */
/* ------------------------------------------------------------------------ */

#define configUSE_MUTEXES                          1   /* exercise 03, log_line() */
#define configUSE_RECURSIVE_MUTEXES                0
#define configUSE_COUNTING_SEMAPHORES              1
#define configUSE_TASK_NOTIFICATIONS               1   /* exercise 04 */
#define configTASK_NOTIFICATION_ARRAY_ENTRIES      1
#define configUSE_EVENT_GROUPS                     1   /* exercise 06 */
#define configQUEUE_REGISTRY_SIZE                  0   /* only used by debuggers */
#define configUSE_CO_ROUTINES                      0   /* old feature, never use */

/* Software timers. The kernel runs them in a "timer service" (daemon) task.
 * None of the exercises needs them yet, but they are switched on so you can
 * try xTimerCreate() in your own experiments. When configUSE_TIMERS is 1 the
 * three settings below are mandatory. */
#define configUSE_TIMERS                           1
#define configTIMER_TASK_PRIORITY                  ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                   10
#define configTIMER_TASK_STACK_DEPTH               ( configMINIMAL_STACK_SIZE * 2 )

/* ------------------------------------------------------------------------ */
/* Hook functions (callbacks from the kernel into our code)                  */
/* They are written in common/main_helpers.c.                                */
/* ------------------------------------------------------------------------ */

/* vApplicationIdleHook(): runs inside the idle task. We use it to sleep the
 * Linux thread a little, so the simulator does not burn 100 % of a CPU core. */
#define configUSE_IDLE_HOOK                        1

/* vApplicationTickHook(): runs on every tick, INSIDE the tick interrupt.
 * In this kit it is also where the simulated ISRs are called from
 * (see "How the ISR is simulated" in README.md). */
#define configUSE_TICK_HOOK                        1

/* vApplicationMallocFailedHook(): called if pvPortMalloc() runs out of heap.
 * Without it, xTaskCreate() and friends just return an error code that is
 * easy to ignore. */
#define configUSE_MALLOC_FAILED_HOOK               1

/* Stack overflow checking does not work on this port (the task's real stack
 * is a Linux thread stack the kernel does not watch), so it is off.
 * MCU: set this to 2 during development and write
 * vApplicationStackOverflowHook(). */
#define configCHECK_FOR_STACK_OVERFLOW             0

/* ------------------------------------------------------------------------ */
/* Optional API functions. 1 = compile it in, 0 = leave it out (saves flash) */
/* ------------------------------------------------------------------------ */

#define INCLUDE_vTaskDelay                         1
#define INCLUDE_xTaskDelayUntil                    1   /* exercise 05 */
#define INCLUDE_vTaskDelete                        1
#define INCLUDE_vTaskSuspend                       1
#define INCLUDE_uxTaskPriorityGet                  1   /* exercise 03 */
#define INCLUDE_vTaskPrioritySet                   1
#define INCLUDE_xTaskGetSchedulerState             1   /* log_line(), timers */
#define INCLUDE_xTaskGetCurrentTaskHandle          1
#define INCLUDE_xSemaphoreGetMutexHolder           1

/* ------------------------------------------------------------------------ */
/* configASSERT: the kernel's built-in sanity checks                         */
/* ------------------------------------------------------------------------ */

/* The kernel calls configASSERT(condition) in many places (for example when
 * you pass a NULL queue handle). If the condition is false, we print the
 * file and line and stop the program, so mistakes are loud instead of
 * silent. vAssertCalled() is in common/main_helpers.c.
 * MCU: you would typically disable interrupts and loop forever, so the
 * debugger can stop there and show you the call stack. */
void vAssertCalled( const char * file_name, unsigned long line_number );

#define configASSERT( condition )                     \
    do                                                \
    {                                                 \
        if( ( condition ) == 0 )                      \
        {                                             \
            vAssertCalled( __FILE__, __LINE__ );      \
        }                                             \
    } while( 0 )

/* MCU (Cortex-M) only, not used by the POSIX port, shown so you recognise
 * them in a real project:
 *   configKERNEL_INTERRUPT_PRIORITY        lowest NVIC priority (tick, PendSV)
 *   configMAX_SYSCALL_INTERRUPT_PRIORITY   ISRs with this priority or LOWER
 *                                          urgency may call ...FromISR()
 *                                          functions; ISRs more urgent than
 *                                          this must not call FreeRTOS at all.
 */

#endif /* FREERTOS_CONFIG_H */
