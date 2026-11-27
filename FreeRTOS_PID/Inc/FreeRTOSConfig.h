/*
 * FreeRTOSConfig.h - ENGG4420 Lab 3, Hot Air Plant PID control on FreeRTOS
 * STM32F429I-DISC1 (Cortex-M4F, 168 MHz), FreeRTOS kernel V10.6.2, port GCC/ARM_CM4F.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
  #include <stdint.h>
  extern uint32_t SystemCoreClock;
#endif

/* ---------------------------------------------------------------- scheduler */
#define configUSE_PREEMPTION                     1
#define configUSE_TIME_SLICING                   1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  1
#define configCPU_CLOCK_HZ                       ( SystemCoreClock )
#define configTICK_RATE_HZ                       ( ( TickType_t ) 1000 )     /* 1 ms tick, same as uC/OS-III */
#define configMAX_PRIORITIES                     ( 10 )                      /* 0 = idle ... 9 = highest      */
#define configMINIMAL_STACK_SIZE                 ( ( uint16_t ) 128 )        /* words                         */
#define configMAX_TASK_NAME_LEN                  ( 16 )
#define configUSE_16_BIT_TICKS                   0
#define configIDLE_SHOULD_YIELD                  1

/* ---------------------------------------------------------------- memory */
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#define configSUPPORT_STATIC_ALLOCATION          0
#define configTOTAL_HEAP_SIZE                    ( ( size_t ) ( 40 * 1024 ) ) /* heap_4: task stacks + TCBs  */

/* ---------------------------------------------------------------- features */
#define configUSE_MUTEXES                        1                           /* with priority inheritance     */
#define configUSE_RECURSIVE_MUTEXES              0
#define configUSE_COUNTING_SEMAPHORES            1
#define configUSE_TASK_NOTIFICATIONS             1
#define configQUEUE_REGISTRY_SIZE                8
#define configUSE_QUEUE_SETS                     0
#define configUSE_NEWLIB_REENTRANT               0                           /* printf is serialised in main.c */
#define configENABLE_BACKWARD_COMPATIBILITY      0
#define configUSE_TIMERS                         0
#define configUSE_CO_ROUTINES                    0

/* ---------------------------------------------------------------- hooks and checks */
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configUSE_MALLOC_FAILED_HOOK             1                           /* vApplicationMallocFailedHook  */
#define configCHECK_FOR_STACK_OVERFLOW           2                           /* vApplicationStackOverflowHook */
#define configUSE_TRACE_FACILITY                 1
#define configGENERATE_RUN_TIME_STATS            0

/* ---------------------------------------------------------------- API functions included */
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_xTaskDelayUntil                  1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_xTaskGetCurrentTaskHandle        1

/* ---------------------------------------------------------------- Cortex-M interrupt priorities
 * The STM32F4 uses 4 priority bits (0 = highest, 15 = lowest).
 * The kernel (SysTick, PendSV) runs at the lowest priority, 15.
 * An interrupt that calls a FreeRTOS "FromISR" function must have a priority number of 5 or more
 * (numerically >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY). The USB OTG_HS interrupt is set to
 * 5 in usbd_conf.c, so CDC_Receive_HS() may call xQueueSendFromISR(). The HAL tick (TIM1, priority 0)
 * never calls FreeRTOS and is therefore allowed above that limit.
 */
#ifdef __NVIC_PRIO_BITS
  #define configPRIO_BITS                        __NVIC_PRIO_BITS
#else
  #define configPRIO_BITS                        4
#endif
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  5
#define configKERNEL_INTERRUPT_PRIORITY          ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY     ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* Stop here on a kernel misuse (for example a FromISR call from an interrupt above priority 5). */
#define configASSERT( x )  if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* Map the FreeRTOS port's handlers onto the CMSIS names used in the vector table. SysTick_Handler
 * is written in stm32f4xx_it.c and calls xPortSysTickHandler() once the scheduler is running. */
#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler

#endif /* FREERTOS_CONFIG_H */
