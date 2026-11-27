/*
*********************************************************************************************************
*
*                                      APPLICATION CONFIGURATION
*
* Filename : app_cfg.h
* Project  : ENGG4420 Lab 3, Hot Air Plant PID control on FreeRTOS (port of the uC/OS-III version)
*********************************************************************************************************
*/

#ifndef  _APP_CFG_H_
#define  _APP_CFG_H_

#include  <stdarg.h>
#include  <stdio.h>

/*
*********************************************************************************************************
*                                           TASK PRIORITIES
*
* FreeRTOS counts priorities the OPPOSITE way to uC/OS-III: a HIGHER number is a MORE urgent task
* (0 is the idle task, configMAX_PRIORITIES - 1 = 9 is the highest). The order of the tasks is the
* same as in the uC/OS-III version:
*
*                       uC/OS-III   FreeRTOS
*   Startup                 2           9     creates every task before any of them runs
*   PID                     3           8     hard: once per 200 ms sample
*   Plant                   4           7     hard: 200 ms period
*   Clock                   5           6     hard: 1 s period
*   Comm                    6           5     keyboard (TeraTerm)
*   Button                  7           4     user button
*   GUI                     8           3     LCD
*   Mgmt                    9           2     TeraTerm data log
*   (idle)                 63           0
*********************************************************************************************************
*/

#define  APP_CFG_STARTUP_TASK_PRIO          9u
#define  APP_CFG_PID_TASK_PRIO              8u
#define  APP_CFG_PLANT_TASK_PRIO            7u
#define  APP_CFG_CLOCK_TASK_PRIO            6u
#define  APP_CFG_COMM_TASK_PRIO             5u
#define  APP_CFG_BTN_TASK_PRIO              4u
#define  APP_CFG_GUI_TASK_PRIO              3u
#define  APP_CFG_MGMT_TASK_PRIO             2u

/*
*********************************************************************************************************
*                                          TASK STACK SIZES
*                       In 32-bit WORDS (FreeRTOS on Cortex-M), same as the uC/OS-III CPU_STK count.
*                       Tasks that format floating point text need the larger stacks.
*********************************************************************************************************
*/

#define  APP_CFG_STARTUP_TASK_STK_SIZE      512u
#define  APP_CFG_PID_TASK_STK_SIZE          512u
#define  APP_CFG_PLANT_TASK_STK_SIZE        512u
#define  APP_CFG_CLOCK_TASK_STK_SIZE        256u
#define  APP_CFG_COMM_TASK_STK_SIZE        1024u
#define  APP_CFG_BTN_TASK_STK_SIZE         1024u
#define  APP_CFG_GUI_TASK_STK_SIZE         1024u
#define  APP_CFG_MGMT_TASK_STK_SIZE        1024u

#endif
