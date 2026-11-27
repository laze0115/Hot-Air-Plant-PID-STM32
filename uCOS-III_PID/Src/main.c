
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  * @Modified by    : Kevin Dong and Graham Thoms for ENGG*4420 Real-Time Systems
  ******************************************************************************
  * This notice applies to any and all portions of this file
  * that are not between comment pairs USER CODE BEGIN and
  * USER CODE END. Other portions of this file, whether 
  * inserted by the user or by software development tools
  * are owned by their respective copyright owners.
  *
  * Copyright (c) 2018 STMicroelectronics International N.V. 
  * All rights reserved.
  *
  * Redistribution and use in source and binary forms, with or without 
  * modification, are permitted, provided that the following conditions are met:
  *
  * 1. Redistribution of source code must retain the above copyright notice, 
  *    this list of conditions and the following disclaimer.
  * 2. Redistributions in binary form must reproduce the above copyright notice,
  *    this list of conditions and the following disclaimer in the documentation
  *    and/or other materials provided with the distribution.
  * 3. Neither the name of STMicroelectronics nor the names of other 
  *    contributors to this software may be used to endorse or promote products 
  *    derived from this software without specific written permission.
  * 4. This software, including modifications and/or derivative works of this 
  *    software, must execute solely and exclusively on microcontroller or
  *    microprocessor devices manufactured by or for STMicroelectronics.
  * 5. Redistribution and use of this software other than as permitted under 
  *    this license is void and will automatically terminate your rights under 
  *    this license. 
  *
  * THIS SOFTWARE IS PROVIDED BY STMICROELECTRONICS AND CONTRIBUTORS "AS IS" 
  * AND ANY EXPRESS, IMPLIED OR STATUTORY WARRANTIES, INCLUDING, BUT NOT 
  * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS FOR A 
  * PARTICULAR PURPOSE AND NON-INFRINGEMENT OF THIRD PARTY INTELLECTUAL PROPERTY
  * RIGHTS ARE DISCLAIMED TO THE FULLEST EXTENT PERMITTED BY LAW. IN NO EVENT 
  * SHALL STMICROELECTRONICS OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
  * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
  * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, 
  * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF 
  * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING 
  * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
  * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
  *
  ******************************************************************************
  */


/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_hal.h"
#include "usb_device.h"
#include "gpio.h"

/* user Includes */
#include "includes.h"
#include <string.h>
#include <stdarg.h>


/*
*********************************************************************************************************
*                                    LAB 3 SETTINGS (change these)
*********************************************************************************************************
*/

/* Sample time. The plant model below is ONLY valid for 200 ms and a blower opening of 50 deg.     */
#define  SAMPLE_TIME_MS        200u
#define  TS_SEC                (SAMPLE_TIME_MS / 1000.0f)

/* Discretized hot air plant from Lab 1 (K = 1.2528, tau = 2 s, Ts = 0.2 s, blower = 50 deg):      */
/*            0.119217                                                                              */
/*   H(z) = ------------     ->   y(n) = 0.119217 u(n-1) + 0.904837 y(n-1)                         */
/*          z - 0.904837                                                                            */
#define  PLANT_B               0.119217f
#define  PLANT_A               0.904837f

/* PID gains from Lab 1 closed-loop Ziegler-Nichols tuning (Ku = 9, Pu = 0.0190 min), in the       */
/* standard analog form the manual asks for: Kc, Ti and Td in MINUTES.                              */
#define  PID_KC                5.4f
#define  PID_TI_MIN            0.0095f
#define  PID_TD_MIN            0.00238f

/* Discrete form used in the code (Lab manual Eq. 3.2):                                             */
/*   s(n) = s(n-1) + e(n)                                                                            */
/*   m(n) = Kp e(n) + Ki s(n) + Kd [e(n) - e(n-1)]                                                  */
/* with Ki = Kp Ts / Ti and Kd = Kp Td / Ts (Ti, Td converted to seconds).                          */
#define  PID_KP                (PID_KC)
#define  PID_KI                (PID_KC * TS_SEC / (PID_TI_MIN * 60.0f))      /* = 1.895 */
#define  PID_KD                (PID_KC * (PID_TD_MIN * 60.0f) / TS_SEC)      /* = 3.856 */

/* 1 = derivative acts on the measurement, -Kd [y(n) - y(n-1)], like the LabVIEW PID VI in Lab 1  */
/*     (no "derivative kick" when the setpoint changes).                                            */
/* 0 = derivative acts on the error, Kd [e(n) - e(n-1)], exactly as written in the lab manual.     */
#define  PID_D_ON_PV           1

/* Controller output limits, same output range (+/-10 V) as the Lab 1 LabVIEW PID.                 */
#define  U_MAX                 10.0f
#define  U_MIN                (-10.0f)

/* Operator input */
#define  SP_INIT_C             40.0f      /* setpoint at start-up, deg C                           */
#define  SP_STEP_C              1.0f      /* keys '1' / '2' change the setpoint by this much        */
#define  SP_MIN_C              25.0f
#define  SP_MAX_C              70.0f
#define  MANUAL_STEP_V          0.5f      /* keys '3' / '4' change the manual output by this much   */

/* LCD graph scales. Key 'z' cycles AUTO -> 3..6 V -> 0..10 V.                                     */
/* AUTO fits the vertical range to the data on the screen and rescales when a value leaves it.      */
/* Fixed scales: values outside the range are drawn on the edge.                                   */
#define  SCALE_AUTO             0u
#define  SCALE_ZOOM             1u
#define  SCALE_FULL             2u
#define  NUM_SCALES             3u
#define  AUTO_MIN_SPAN_V        1.0f      /* AUTO never zooms in tighter than 1 V top to bottom     */
#define  GRAPH_ZOOM_VMIN        3.0f
#define  GRAPH_ZOOM_VMAX        6.0f
#define  GRAPH_ZOOM_GRID        0.5f      /* dotted grid line every 0.5 V                           */
#define  GRAPH_FULL_VMIN        0.0f
#define  GRAPH_FULL_VMAX       10.0f
#define  GRAPH_FULL_GRID        2.0f
#define  GRAPH_ZOOM_PX          3u        /* zoomed: 3 pixels per sample = 14 s per screen          */
#define  GRAPH_FULL_PX          1u        /* full:   1 pixel  per sample = 42 s per screen          */

/* Modes */
#define  MODE_MANUAL            0u
#define  MODE_AUTO              1u

/* LEDs on the STM32F429I-DISC1 (bsp_led.c): 3 = green LD3, 4 = red LD4, 0 = both              */
#define  LED_HEARTBEAT          3u
#define  LED_AUTO               4u        /* on = AUTO, off = MANUAL                               */

#define  MS_TO_TICKS(ms)       ((OS_TICK)(((ms) * OS_CFG_TICK_RATE_HZ) / 1000u))


/*
*********************************************************************************************************
*                                      SHARED DATA STRUCTURE
*
* Every task reads and writes the plant/controller state through this structure only, and only
* while holding DataMutex (Figure 3.4 of the lab manual).
*********************************************************************************************************
*/

typedef struct {
    float     sp_temp;        /* setpoint set by the operator, deg C                              */
    float     sp_volt;        /* setpoint converted to volts, used by the PID                     */
    float     pv;             /* plant output voltage (process variable, "temperature")           */
    float     mv;             /* controller output = plant input voltage                          */
    float     manual_out;     /* output used in MANUAL mode                                       */
    uint8_t   mode;           /* MODE_MANUAL or MODE_AUTO                                         */
    uint8_t   log_on;         /* 1 = stream the data to TeraTerm                                  */
    uint8_t   scale;          /* graph scale: SCALE_AUTO, SCALE_ZOOM or SCALE_FULL                */
    uint32_t  sample_n;       /* number of plant samples since start-up                           */
    uint32_t  period_ms;      /* measured time between the last two plant samples                 */
    uint32_t  period_min_ms;  /* shortest and longest sample period seen (timing accuracy)        */
    uint32_t  period_max_ms;
    uint8_t   hh, mm, ss;     /* running clock                                                    */
} PlantData_t;

static PlantData_t  g_data;


/* Private variables ---------------------------------------------------------*/
uint8_t RxData[256];                 /* filled by CDC_Receive_HS() in usbd_cdc_if.c                */
uint32_t data_received = 0;


static  OS_TCB   StartupTaskTCB;
static  CPU_STK  StartupTaskStk[APP_CFG_STARTUP_TASK_STK_SIZE];

static  OS_TCB   PidTaskTCB;
static  CPU_STK  PidTaskStk[APP_CFG_PID_TASK_STK_SIZE];

static  OS_TCB   PlantTaskTCB;
static  CPU_STK  PlantTaskStk[APP_CFG_PLANT_TASK_STK_SIZE];

static  OS_TCB   ClockTaskTCB;
static  CPU_STK  ClockTaskStk[APP_CFG_CLOCK_TASK_STK_SIZE];

static  OS_TCB   CommTaskTCB;
static  CPU_STK  CommTaskStk[APP_CFG_COMM_TASK_STK_SIZE];

static  OS_TCB   BtnTaskTCB;
static  CPU_STK  BtnTaskStk[APP_CFG_BTN_TASK_STK_SIZE];

static  OS_TCB   GuiTaskTCB;
static  CPU_STK  GuiTaskStk[APP_CFG_GUI_TASK_STK_SIZE];

static  OS_TCB   MgmtTaskTCB;
static  CPU_STK  MgmtTaskStk[APP_CFG_MGMT_TASK_STK_SIZE];

OS_Q             CommQ;              /* USB receive ISR -> CommTask (keystrokes)                   */
static OS_MUTEX  DataMutex;          /* protects g_data                                            */
static OS_MUTEX  PrintMutex;         /* protects the USB virtual COM port                          */
static OS_SEM    SampleSem;          /* PlantTask -> PidTask: "a new output sample is ready"       */
static OS_MUTEX  FmtMutex;           /* snprintf is not thread safe in newlib-nano (see VFmt)       */

extern USBD_HandleTypeDef hUsbDeviceHS;


/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* user private function prototypes */
static  void  AppTaskCreate (void);
static  void  CreateTask    (OS_TCB *p_tcb, CPU_CHAR *p_name, OS_TASK_PTR p_task,
                             OS_PRIO prio, CPU_STK *p_stk, CPU_STK_SIZE stk_size);
static  void  StartupTask   (void *p_arg);
static  void  PidTask       (void *p_arg);
static  void  PlantTask     (void *p_arg);
static  void  ClockTask     (void *p_arg);
static  void  CommTask      (void *p_arg);
static  void  BtnTask       (void *p_arg);
static  void  GuiTask       (void *p_arg);
static  void  MgmtTask      (void *p_arg);

static  void  DataLock      (void);
static  void  DataUnlock    (void);
static  void  SetMode       (uint8_t mode);
static  void  UsbPrintf     (const char *fmt, ...);
static  int   VFmt          (char *buf, size_t size, const char *fmt, va_list ap);
static  int   Fmt           (char *buf, size_t size, const char *fmt, ...);
static  void  PrintHelp     (void);

static float TempToVoltage(float temp);
static float VoltageToTemp(float volt);


/**
  * @brief  The application entry point.
  * @retval None
  */
int main(void)
{

  OS_ERR  os_err;

  /* MCU Configuration----------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  BSP_ClkInit();                                              /* Initialize the main clock                            */
  BSP_IntInit();                                              /* Initialize the interrupt vector table.               */
  BSP_OS_TickInit();                                          /* Initialize kernel tick timer                         */

  Mem_Init();                                                 /* Initialize Memory Managment Module                   */
  CPU_IntDis();                                               /* Disable all Interrupts                               */
  CPU_Init();                                                 /* Initialize the uC/CPU services                       */
  Math_Init();                                                /* Initialize Mathematical Module                       */

  OSInit(&os_err);                                            /* Initialize uC/OS-III                                 */
  if (os_err != OS_ERR_NONE) {
      while (1);
  }

  App_OS_SetAllHooks();                                       /* Set all applications hooks                           */

  /* Initial state of the shared data (start in MANUAL with 0 V output). */
  memset(&g_data, 0, sizeof(g_data));
  g_data.sp_temp       = SP_INIT_C;
  g_data.sp_volt       = TempToVoltage(SP_INIT_C);
  g_data.mode          = MODE_MANUAL;
  g_data.manual_out    = 0.0f;
  g_data.log_on        = 1u;
  g_data.scale         = SCALE_AUTO;
  g_data.period_min_ms = 0xFFFFFFFFu;

  /* Kernel objects */
  OSQCreate(&CommQ, "Comm Queue", 10, &os_err);
  OSMutexCreate(&DataMutex,  "Data Mutex",  &os_err);
  OSMutexCreate(&PrintMutex, "Print Mutex", &os_err);
  OSSemCreate(&SampleSem, "Sample Ready Sem", 0, &os_err);
  OSMutexCreate(&FmtMutex, "Format Mutex", &os_err);

  CreateTask(&StartupTaskTCB, "Startup Task", StartupTask,
             APP_CFG_STARTUP_TASK_PRIO, StartupTaskStk, APP_CFG_STARTUP_TASK_STK_SIZE);

  OSStart(&os_err);                                           /* Start multitasking (i.e. give control to uC/OS-III)  */

  while (DEF_ON) {}                                            /* Should Never Get Here.                               */

}

/**********************************************************************************************************
*                                            STARTUP TASK
*
* Description : Initializes the tick, the peripherals and the LCD, then creates the application tasks.
*               It has the highest application priority so all tasks are created before any of them
*               runs. Afterwards it only blinks the green heartbeat LED once per second.
*********************************************************************************************************
*/

static  void  StartupTask (void *p_arg)
{
  OS_ERR  os_err;
  (void)p_arg;

  OS_TRACE_INIT();                                            /* Initialize the uC/OS-III Trace recorder              */

  BSP_OS_TickEnable();                                        /* Enable the tick timer and interrupt                  */
  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USB_DEVICE_Init();

  BSP_LED_Init();
  BSP_LED_On(0);                                              /* both LEDs off (bsp_led.c On/Off are swapped on DISC1) */

  MX_DMA2D_Init();
  MX_FMC_Init();
  MX_I2C3_Init();
  MX_LTDC_Init();
  MX_SPI5_Init();

  BSP_LCD_Init();
  BSP_LCD_LayerDefaultInit(LCD_BACKGROUND_LAYER, LCD_FRAME_BUFFER);
  BSP_LCD_LayerDefaultInit(LCD_FOREGROUND_LAYER, LCD_FRAME_BUFFER);
  BSP_LCD_SelectLayer(LCD_FOREGROUND_LAYER);
  BSP_LCD_DisplayOn();
  BSP_LCD_Clear(LCD_COLOR_WHITE);

#ifdef CPU_CFG_INT_DIS_MEAS_EN
  CPU_IntDisMeasMaxCurReset();
#endif

  AppTaskCreate();                                            /* Create Application tasks                             */

  while (DEF_TRUE) {                                          /* Task body, always written as an infinite loop.       */
      BSP_LED_Toggle(LED_HEARTBEAT);
      OSTimeDlyHMSM(0u, 0u, 1u, 0u,
                    OS_OPT_TIME_HMSM_STRICT,
                    &os_err);
  }
}

/**********************************************************************************************************
*                                          AppTaskCreate()
*********************************************************************************************************
*/

static  void  AppTaskCreate (void)
{
    CreateTask(&PidTaskTCB,   "PID Task",   PidTask,   APP_CFG_PID_TASK_PRIO,   PidTaskStk,   APP_CFG_PID_TASK_STK_SIZE);
    CreateTask(&PlantTaskTCB, "Plant Task", PlantTask, APP_CFG_PLANT_TASK_PRIO, PlantTaskStk, APP_CFG_PLANT_TASK_STK_SIZE);
    CreateTask(&ClockTaskTCB, "Clock Task", ClockTask, APP_CFG_CLOCK_TASK_PRIO, ClockTaskStk, APP_CFG_CLOCK_TASK_STK_SIZE);
    CreateTask(&CommTaskTCB,  "Comm Task",  CommTask,  APP_CFG_COMM_TASK_PRIO,  CommTaskStk,  APP_CFG_COMM_TASK_STK_SIZE);
    CreateTask(&BtnTaskTCB,   "Button Task",BtnTask,   APP_CFG_BTN_TASK_PRIO,   BtnTaskStk,   APP_CFG_BTN_TASK_STK_SIZE);
    CreateTask(&GuiTaskTCB,   "GUI Task",   GuiTask,   APP_CFG_GUI_TASK_PRIO,   GuiTaskStk,   APP_CFG_GUI_TASK_STK_SIZE);
    CreateTask(&MgmtTaskTCB,  "Mgmt Task",  MgmtTask,  APP_CFG_MGMT_TASK_PRIO,  MgmtTaskStk,  APP_CFG_MGMT_TASK_STK_SIZE);
}

/* Same OSTaskCreate() call as the base code, wrapped so each task is one line above. */
static  void  CreateTask (OS_TCB *p_tcb, CPU_CHAR *p_name, OS_TASK_PTR p_task,
                          OS_PRIO prio, CPU_STK *p_stk, CPU_STK_SIZE stk_size)
{
    OS_ERR  os_err;

    OSTaskCreate(p_tcb,
                 p_name,
                 p_task,
                 0u,
                 prio,
                &p_stk[0u],
                 p_stk[stk_size / 10u],                       /* stack limit at 10% (for stack checking)              */
                 stk_size,
                 0u,
                 0u,
                 0u,
                (OS_OPT_TASK_STK_CHK | OS_OPT_TASK_STK_CLR),
                &os_err);
    if (os_err != OS_ERR_NONE) {
        while (1);
    }
}


/**********************************************************************************************************
*                                            PLANT TASK
*
* Description : The discretized transfer function of the Hot Air Plant from Lab 1:
*
*                         0.119217
*                H(z) = ---------------        y(n) = 0.119217 u(n-1) + 0.904837 y(n-1)
*                        z - 0.904837
*
*               using settings: Sample Time = 200 ms, Blower opening = 50.
*
*               Runs strictly every 200 ms (OS_OPT_TIME_PERIODIC, so the period does not drift).
*               Each sample it applies the latest controller output u, computes the new output y,
*               measures its own period (for the timing-accuracy discussion) and signals the PID task
*               through SampleSem, like a sensor reporting that a new reading is available.
*********************************************************************************************************
*/

static void PlantTask(void *p_arg)
{
    OS_ERR   os_err;
    OS_TICK  now;
    OS_TICK  last;
    uint32_t period;
    float    u;
    float    y = 0.0f;

    (void)p_arg;
    last = OSTimeGet(&os_err);

    while (DEF_TRUE) {
        OSTimeDly(MS_TO_TICKS(SAMPLE_TIME_MS), OS_OPT_TIME_PERIODIC, &os_err);

        now    = OSTimeGet(&os_err);
        period = (uint32_t)((now - last) * 1000u / OS_CFG_TICK_RATE_HZ);
        last   = now;

        DataLock();
        u = g_data.mv;                                        /* plant input = controller output     */
        y = PLANT_B * u + PLANT_A * y;                        /* plant output                        */
        g_data.pv        = y;
        g_data.period_ms = period;
        g_data.sample_n++;
        if (g_data.sample_n > 1u) {                           /* first period is not a full period   */
            if (period < g_data.period_min_ms) g_data.period_min_ms = period;
            if (period > g_data.period_max_ms) g_data.period_max_ms = period;
        }
        DataUnlock();

        OSSemPost(&SampleSem, OS_OPT_POST_1, &os_err);        /* wake the PID task                   */
    }
}


/**********************************************************************************************************
*                                             PID TASK
*
* Description : Runs once per plant sample (waits on SampleSem posted by the plant task).
*
*               AUTO   : e(n) = r(n) - y(n)
*                        s(n) = s(n-1) + e(n)
*                        m(n) = Kp e(n) + Ki s(n) + Kd [derivative term]
*                        The output is limited to [U_MIN, U_MAX]; while it is limited the sum s is not
*                        updated (anti-windup), like the LabVIEW PID VI.
*
*               MANUAL : m(n) = operator's manual output. The sum s is continuously set so that
*                        Kp e + Ki s equals the manual output, so switching MANUAL -> AUTO starts the
*                        PID from the current output (bumpless transfer).
*********************************************************************************************************
*/

static void PidTask(void *p_arg)
{
    OS_ERR  os_err;
    CPU_TS  ts;
    float   r, y, e, u, d, s_new;
    float   s      = 0.0f;                                    /* sum of the errors                   */
    float   y_prev = 0.0f;
    float   e_prev = 0.0f;
    uint8_t mode;
    float   u_manual;

    (void)p_arg;

    while (DEF_TRUE) {
        OSSemPend(&SampleSem, 0, OS_OPT_PEND_BLOCKING, &ts, &os_err);

        DataLock();
        r        = g_data.sp_volt;
        y        = g_data.pv;
        mode     = g_data.mode;
        u_manual = g_data.manual_out;
        DataUnlock();

        e = r - y;

        if (mode == MODE_AUTO) {
            s_new = s + e;
#if PID_D_ON_PV
            d = -(y - y_prev);
            (void)e_prev;
#else
            d = e - e_prev;
#endif
            u = PID_KP * e + PID_KI * s_new + PID_KD * d;

            if (u > U_MAX) {
                u = U_MAX;                                    /* saturated: hold the integral        */
            } else if (u < U_MIN) {
                u = U_MIN;
            } else {
                s = s_new;
            }
        } else {
            u = u_manual;
            if (u > U_MAX) u = U_MAX;
            if (u < U_MIN) u = U_MIN;
            s = (u - PID_KP * e) / PID_KI;                    /* bumpless transfer to AUTO           */
        }

        y_prev = y;
        e_prev = e;

        DataLock();
        g_data.mv = u;
        DataUnlock();

        OSTaskSemPost(&MgmtTaskTCB, OS_OPT_POST_NONE, &os_err);   /* let the log task print this sample */
    }
}


/**********************************************************************************************************
*                                            CLOCK TASK
*
* Description : Running clock HH:MM:SS since start-up, updated strictly every 1 s.
*********************************************************************************************************
*/

static void ClockTask(void *p_arg)
{
    OS_ERR  os_err;
    (void)p_arg;

    while (DEF_TRUE) {
        OSTimeDly(MS_TO_TICKS(1000u), OS_OPT_TIME_PERIODIC, &os_err);

        DataLock();
        if (++g_data.ss >= 60u) {
            g_data.ss = 0u;
            if (++g_data.mm >= 60u) {
                g_data.mm = 0u;
                if (++g_data.hh >= 24u) {
                    g_data.hh = 0u;
                }
            }
        }
        DataUnlock();
    }
}


/*
*********************************************************************************************************
*                                            COMM TASK
*
* Description : Operator input from the keyboard (TeraTerm). The USB receive interrupt
*               (CDC_Receive_HS in usbd_cdc_if.c) posts every packet to CommQ. TeraTerm sends one
*               packet per keystroke, so the commands are single keys:
*
*                 1 / 2 : setpoint +1 C / -1 C
*                 3 / 4 : manual output +0.5 V / -0.5 V
*                 a / m : AUTO / MANUAL
*                 p     : pause / resume the data stream
*                 z     : graph scale AUTO / 3-6 V / 0-10 V
*                 h     : help
*********************************************************************************************************
*/

static  void  CommTask (void *p_arg)
{
  OS_ERR       os_err;
  void        *p_msg;
  OS_MSG_SIZE  msg_size = 0;
  CPU_TS       ts;
  char         rx[32];
  uint32_t     i;
  uint32_t     n;

  (void)p_arg;

  while (DEF_TRUE) {                                          /* Task body, always written as an infinite loop.       */
    p_msg = OSQPend(&CommQ,
                     0,
                     OS_OPT_PEND_BLOCKING,
                    &msg_size,
                    &ts,
                    &os_err);

    if ((os_err != OS_ERR_NONE) || (p_msg == 0) || (msg_size == 0u)) {
        continue;
    }

    /* Copy out of RxData right away: the USB interrupt reuses that buffer. */
    n = (msg_size < sizeof(rx)) ? msg_size : (sizeof(rx) - 1u);
    memcpy(rx, p_msg, n);
    rx[n] = '\0';

    for (i = 0u; (i < n) && (rx[i] != '\0'); i++) {
        switch (rx[i]) {
            case '1':
            case '2':
                DataLock();
                g_data.sp_temp += (rx[i] == '1') ? SP_STEP_C : -SP_STEP_C;
                if (g_data.sp_temp > SP_MAX_C) g_data.sp_temp = SP_MAX_C;
                if (g_data.sp_temp < SP_MIN_C) g_data.sp_temp = SP_MIN_C;
                g_data.sp_volt = TempToVoltage(g_data.sp_temp);
                DataUnlock();
                UsbPrintf(">> Setpoint = %.1f C (%.4f V)\r\n", g_data.sp_temp, g_data.sp_volt);
                break;

            case '3':
            case '4':
                DataLock();
                g_data.manual_out += (rx[i] == '3') ? MANUAL_STEP_V : -MANUAL_STEP_V;
                if (g_data.manual_out > U_MAX) g_data.manual_out = U_MAX;
                if (g_data.manual_out < U_MIN) g_data.manual_out = U_MIN;
                DataUnlock();
                UsbPrintf(">> Manual output = %.2f V%s\r\n", g_data.manual_out,
                          (g_data.mode == MODE_AUTO) ? " (used only in MANUAL mode)" : "");
                break;

            case 'a':
            case 'A':
                DataLock();
                SetMode(MODE_AUTO);
                DataUnlock();
                UsbPrintf(">> Mode = AUTO\r\n");
                break;

            case 'm':
            case 'M':
                DataLock();
                SetMode(MODE_MANUAL);
                DataUnlock();
                UsbPrintf(">> Mode = MANUAL (manual output starts at %.2f V)\r\n", g_data.manual_out);
                break;

            case 'p':
            case 'P':
                DataLock();
                g_data.log_on = !g_data.log_on;
                DataUnlock();
                UsbPrintf(">> Data stream %s\r\n", g_data.log_on ? "resumed" : "paused (press p to resume)");
                break;

            case 'z':
            case 'Z':
                DataLock();
                g_data.scale = (uint8_t)((g_data.scale + 1u) % NUM_SCALES);
                n = g_data.scale;
                DataUnlock();
                UsbPrintf(">> Graph scale: %s\r\n", (n == SCALE_AUTO) ? "AUTO" : (n == SCALE_ZOOM) ? "3-6 V" : "0-10 V");
                break;

            case 'h':
            case 'H':
            case '?':
                PrintHelp();
                break;

            default:                                          /* ignore Enter and other keys         */
                break;
        }
    }
  }
}

/**********************************************************************************************************
*                                            BUTTON TASK
*
* Description : The blue user button toggles AUTO / MANUAL. The button is polled every 20 ms and the
*               mode changes once per press (on the released -> pressed edge), which also debounces it.
*********************************************************************************************************
*/

static  void  BtnTask (void *p_arg)
{
  OS_ERR   os_err;
  uint8_t  pressed;
  uint8_t  was_pressed = 0u;
  uint8_t  new_mode;

  (void)p_arg;

  while (DEF_TRUE) {                                          /* Task body, always written as an infinite loop.       */
    OSTimeDlyHMSM(0u, 0u, 0u, 20u,
                  OS_OPT_TIME_HMSM_STRICT,
                  &os_err);

    pressed = (HAL_GPIO_ReadPin(KEY_BUTTON_GPIO_PORT, KEY_BUTTON_PIN) == GPIO_PIN_SET) ? 1u : 0u;

    if (pressed && !was_pressed) {
        DataLock();
        new_mode = (g_data.mode == MODE_AUTO) ? MODE_MANUAL : MODE_AUTO;
        SetMode(new_mode);
        DataUnlock();
        UsbPrintf(">> Button: mode = %s\r\n", (new_mode == MODE_AUTO) ? "AUTO" : "MANUAL");
    }
    was_pressed = pressed;
  }
}


/**********************************************************************************************************
*                                             GUI TASK
*
* Description : LCD layout following Figure 3.3 of the lab manual (portrait, 240 x 320):
*
*                 +--------------------------------+
*                 |  HOT AIR PLANT - PID CONTROL   |  title
*                 |  graph: Vout (blue) and        |  one point per sample, 42 s per screen
*                 |         Vref (red) vs time     |
*                 |  Mode / Vref / Vout / Vin /    |  general settings, refreshed every 5 s
*                 |  Ts / gains                    |  (mode is shown as soon as it changes)
*                 |  TIME: HH:MM:SS                |  every 1 s
*                 |  names / course                |
*                 +--------------------------------+
*
*               This is the only task that draws on the LCD (the BSP LCD driver is not thread safe).
*********************************************************************************************************
*/

#define  GRAPH_X0         26u                 /* plot area: x 26..235, y 24..163                 */
#define  GRAPH_Y0         24u
#define  GRAPH_W         210u                 /* 210 samples x 0.2 s = 42 s per screen           */
#define  GRAPH_H         140u

#define  PANEL_Y         182u                 /* first line of the settings panel                */
#define  LINE_H           14u
#define  TIME_Y          268u
#define  FOOTER_Y        290u

static float    g_vmin  = GRAPH_ZOOM_VMIN;    /* current vertical range                          */
static float    g_vmax  = GRAPH_ZOOM_VMAX;
static float    g_vgrid = GRAPH_ZOOM_GRID;
static uint16_t g_px    = GRAPH_ZOOM_PX;       /* pixels per sample                               */
static uint8_t  g_scale = SCALE_AUTO;

/* The points currently on the screen, kept so the plot can be redrawn after an auto-rescale.      */
static float    g_buf_pv[GRAPH_W];
static float    g_buf_sp[GRAPH_W];
static uint16_t g_npts  = 0u;

static uint16_t VoltToY(float v)
{
    if (v < g_vmin) v = g_vmin;                /* out of range: draw on the edge                  */
    if (v > g_vmax) v = g_vmax;
    return (uint16_t)(GRAPH_Y0 + GRAPH_H - 1u - (uint16_t)((v - g_vmin) / (g_vmax - g_vmin) * (GRAPH_H - 1u) + 0.5f));
}

/* Writes one line of Font12 text, padded with spaces so it erases the previous text. */
static void LcdLine(uint16_t y, uint32_t color, const char *text)
{
    char line[35];

    Fmt(line, sizeof(line), "%-34s", text);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetTextColor(color);
    BSP_LCD_DisplayStringAt(2u, y, (uint8_t *)line, LEFT_MODE);
}

static void GuiClearPlot(void)
{
    uint16_t x;
    float    v;

    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_FillRect(GRAPH_X0, GRAPH_Y0, GRAPH_W, GRAPH_H);

    /* dotted grid lines */
    for (v = g_vmin + g_vgrid; v < g_vmax - 0.001f; v += g_vgrid) {
        for (x = GRAPH_X0; x < GRAPH_X0 + GRAPH_W; x += 4u) {
            BSP_LCD_DrawPixel(x, VoltToY(v), LCD_COLOR_LIGHTGRAY);
        }
    }
}

/* Redraws the time legend and the vertical axis labels for the current range. */
static void GuiDrawAxis(void)
{
    char        lbl[12];
    char        leg[30];
    const char *fmt;
    float       mid = (g_vmin + g_vmax) / 2.0f;

    /* legend: scale and time per screen */
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_FillRect(GRAPH_X0 + 75u, GRAPH_Y0 + GRAPH_H + 4u, 240u - (GRAPH_X0 + 75u), 10u);
    BSP_LCD_SetFont(&Font8);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
    Fmt(leg, sizeof(leg), "%s, %u s per screen",
             (g_scale == SCALE_AUTO) ? "auto" : (g_scale == SCALE_ZOOM) ? "3-6 V" : "0-10 V",
             (unsigned)((GRAPH_W / g_px) * SAMPLE_TIME_MS / 1000u));
    BSP_LCD_DisplayStringAt(GRAPH_X0 + 75u, GRAPH_Y0 + GRAPH_H + 5u, (uint8_t *)leg, LEFT_MODE);

    /* erase the old labels */
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_FillRect(0u, GRAPH_Y0, GRAPH_X0 - 2u, GRAPH_H + 1u);

    /* labels: top, middle, bottom (as many decimals as the grid needs) */
    fmt = (g_vgrid < 0.5f) ? "%.2f" : (g_vgrid < 1.0f) ? "%.1f" : "%.0fV";
    BSP_LCD_SetFont(&Font8);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);
    Fmt(lbl, sizeof(lbl), fmt, g_vmax);
    BSP_LCD_DisplayStringAt(1u, VoltToY(g_vmax), (uint8_t *)lbl, LEFT_MODE);
    Fmt(lbl, sizeof(lbl), fmt, mid);
    BSP_LCD_DisplayStringAt(1u, VoltToY(mid) - 4u, (uint8_t *)lbl, LEFT_MODE);
    Fmt(lbl, sizeof(lbl), fmt, g_vmin);
    BSP_LCD_DisplayStringAt(1u, VoltToY(g_vmin) - 7u, (uint8_t *)lbl, LEFT_MODE);
}

/* Draws point i of the buffer, joined to point i-1. */
static void GuiDrawPoint(uint16_t i)
{
    uint16_t x = GRAPH_X0 + i * g_px;

    if (i == 0u) {
        BSP_LCD_DrawPixel(x, VoltToY(g_buf_sp[0]), LCD_COLOR_RED);
        BSP_LCD_DrawPixel(x, VoltToY(g_buf_pv[0]), LCD_COLOR_BLUE);
    } else {
        BSP_LCD_SetTextColor(LCD_COLOR_RED);
        BSP_LCD_DrawLine(x - g_px, VoltToY(g_buf_sp[i - 1u]), x, VoltToY(g_buf_sp[i]));
        BSP_LCD_SetTextColor(LCD_COLOR_BLUE);
        BSP_LCD_DrawLine(x - g_px, VoltToY(g_buf_pv[i - 1u]), x, VoltToY(g_buf_pv[i]));
    }
}

/* AUTO: choose a tidy range that fits every point on the screen, then redraw everything. */
static void GuiAutoFit(void)
{
    uint16_t i;
    float    lo = g_buf_pv[0];
    float    hi = g_buf_pv[0];
    float    pad, span, c;

    for (i = 0u; i < g_npts; i++) {
        if (g_buf_pv[i] < lo) lo = g_buf_pv[i];
        if (g_buf_pv[i] > hi) hi = g_buf_pv[i];
        if (g_buf_sp[i] < lo) lo = g_buf_sp[i];
        if (g_buf_sp[i] > hi) hi = g_buf_sp[i];
    }

    pad = 0.15f * (hi - lo);                   /* headroom so it does not rescale every sample    */
    if (pad < 0.1f) pad = 0.1f;
    lo -= pad;
    hi += pad;
    if ((hi - lo) < AUTO_MIN_SPAN_V) {
        c  = (lo + hi) / 2.0f;
        lo = c - AUTO_MIN_SPAN_V / 2.0f;
        hi = c + AUTO_MIN_SPAN_V / 2.0f;
    }

    span = hi - lo;                            /* grid step that gives 4 to 6 grid lines          */
    g_vgrid = (span <= 1.5f) ? 0.25f : (span <= 3.0f) ? 0.5f : (span <= 6.0f) ? 1.0f : 2.0f;
    g_vmin  = floorf(lo / g_vgrid) * g_vgrid;  /* round out to the grid                           */
    g_vmax  = ceilf(hi / g_vgrid) * g_vgrid;

    GuiDrawAxis();
    GuiClearPlot();
    for (i = 0u; i < g_npts; i++) {
        GuiDrawPoint(i);
    }
}

/* Starts a new screen of the plot at the left edge. */
static void GuiRestartPlot(void)
{
    g_npts = 0u;
    GuiClearPlot();                            /* AUTO picks its range at the first point          */
}

/* Adds one sample to the plot. */
static void GuiAddPoint(float pv, float sp)
{
    uint16_t max_pts = (uint16_t)((GRAPH_W - 1u) / g_px + 1u);

    if (g_npts >= max_pts) {                   /* screen full: start again                        */
        GuiRestartPlot();
    }
    g_buf_pv[g_npts] = pv;
    g_buf_sp[g_npts] = sp;
    g_npts++;

    if ((g_scale == SCALE_AUTO) &&
        ((g_npts == 1u) || (pv < g_vmin) || (pv > g_vmax) || (sp < g_vmin) || (sp > g_vmax))) {
        GuiAutoFit();                          /* first point or out of range: rescale            */
    } else {
        GuiDrawPoint(g_npts - 1u);
    }
}

/* Selects AUTO, 3..6 V or 0..10 V, redraws the axis and restarts the plot. */
static void GuiSetScale(uint8_t scale)
{
    g_scale = scale;
    if (scale == SCALE_FULL) {
        g_vmin = GRAPH_FULL_VMIN;  g_vmax = GRAPH_FULL_VMAX;  g_vgrid = GRAPH_FULL_GRID;  g_px = GRAPH_FULL_PX;
    } else {
        g_vmin = GRAPH_ZOOM_VMIN;  g_vmax = GRAPH_ZOOM_VMAX;  g_vgrid = GRAPH_ZOOM_GRID;  g_px = GRAPH_ZOOM_PX;
    }
    GuiDrawAxis();
    GuiRestartPlot();
}

/* Start-up screen with the full names, shown for SPLASH_TIME_S after every reset. */
#define  SPLASH_TIME_S     3u

static void GuiDrawSplash(void)
{
    BSP_LCD_Clear(LCD_COLOR_WHITE);

    /* top band */
    BSP_LCD_SetTextColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_FillRect(0u, 0u, 240u, 120u);
    BSP_LCD_SetBackColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_SetFont(&Font24);
    BSP_LCD_DisplayStringAt(0u, 14u, (uint8_t *)"ENGG4420", CENTER_MODE);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_DisplayStringAt(0u, 42u, (uint8_t *)"Real-Time Systems Design", CENTER_MODE);
    BSP_LCD_SetFont(&Font16);
    BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
    BSP_LCD_DisplayStringAt(0u, 68u, (uint8_t *)"Lab 3", CENTER_MODE);
    BSP_LCD_DisplayStringAt(0u, 88u, (uint8_t *)"Hot Air Plant PID", CENTER_MODE);

    /* group and names */
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_SetTextColor(LCD_COLOR_GRAY);
    BSP_LCD_DisplayStringAt(0u, 134u, (uint8_t *)"Friday - Group 2", CENTER_MODE);

    BSP_LCD_SetFont(&Font16);
    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);
    BSP_LCD_DisplayStringAt(0u, 158u, (uint8_t *)"Elijah Fernandes", CENTER_MODE);
    BSP_LCD_DisplayStringAt(0u, 182u, (uint8_t *)"Cole Makye",       CENTER_MODE);
    BSP_LCD_DisplayStringAt(0u, 206u, (uint8_t *)"Lara Ezzeddine",   CENTER_MODE);
    BSP_LCD_DisplayStringAt(0u, 230u, (uint8_t *)"Adwit Gupta",      CENTER_MODE);

    /* bottom band */
    BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
    BSP_LCD_FillRect(0u, FOOTER_Y, 240u, 320u - FOOTER_Y);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_SetBackColor(LCD_COLOR_YELLOW);
    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);
    BSP_LCD_DisplayStringAt(0u, FOOTER_Y + 9u, (uint8_t *)"uC/OS-III  -  STM32F429I", CENTER_MODE);
}

static void GuiDrawStatic(void)
{
    BSP_LCD_Clear(LCD_COLOR_WHITE);

    /* title bar */
    BSP_LCD_SetTextColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_FillRect(0u, 0u, 240u, 20u);
    BSP_LCD_SetFont(&Font16);
    BSP_LCD_SetBackColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_DisplayStringAt(0u, 2u, (uint8_t *)"HOT AIR PLANT - PID", CENTER_MODE);

    /* axes and labels */
    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);
    BSP_LCD_DrawVLine(GRAPH_X0 - 1u, GRAPH_Y0, GRAPH_H + 1u);
    BSP_LCD_DrawHLine(GRAPH_X0 - 1u, GRAPH_Y0 + GRAPH_H, GRAPH_W + 1u);

    BSP_LCD_SetFont(&Font8);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetTextColor(LCD_COLOR_BLUE);
    BSP_LCD_DisplayStringAt(GRAPH_X0,       GRAPH_Y0 + GRAPH_H + 5u, (uint8_t *)"Vout", LEFT_MODE);
    BSP_LCD_SetTextColor(LCD_COLOR_RED);
    BSP_LCD_DisplayStringAt(GRAPH_X0 + 35u, GRAPH_Y0 + GRAPH_H + 5u, (uint8_t *)"Vref", LEFT_MODE);

    /* footer: names and course */
    BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
    BSP_LCD_FillRect(0u, FOOTER_Y, 240u, 320u - FOOTER_Y);
    BSP_LCD_SetFont(&Font12);
    BSP_LCD_SetBackColor(LCD_COLOR_YELLOW);
    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);
    BSP_LCD_DisplayStringAt(0u, FOOTER_Y + 2u,  (uint8_t *)"Elijah  Cole  Lara  Adwit",       CENTER_MODE);
    BSP_LCD_DisplayStringAt(0u, FOOTER_Y + 16u, (uint8_t *)"ENGG4420 Lab 3 - Fri Group 2",   CENTER_MODE);
}

static void GuiDrawMode(uint8_t mode)
{
    if (mode == MODE_AUTO) {
        LcdLine(PANEL_Y, LCD_COLOR_DARKGREEN, "Mode : AUTO");
    } else {
        LcdLine(PANEL_Y, LCD_COLOR_ORANGE,    "Mode : MANUAL");
    }
}

static void GuiDrawValues(const PlantData_t *d)
{
    char txt[40];

    Fmt(txt, sizeof(txt), "Vref : %7.4f V  (%5.1f C)", d->sp_volt, d->sp_temp);
    LcdLine(PANEL_Y + 1u * LINE_H, LCD_COLOR_RED, txt);

    Fmt(txt, sizeof(txt), "Vout : %7.4f V  (%5.1f C)", d->pv, VoltageToTemp(d->pv));
    LcdLine(PANEL_Y + 2u * LINE_H, LCD_COLOR_BLUE, txt);

    Fmt(txt, sizeof(txt), "Vin  : %7.4f V  (controller)", d->mv);
    LcdLine(PANEL_Y + 3u * LINE_H, LCD_COLOR_BLACK, txt);

    Fmt(txt, sizeof(txt), "Ts   : %u ms  (last %lu ms)", (unsigned)SAMPLE_TIME_MS, (unsigned long)d->period_ms);
    LcdLine(PANEL_Y + 4u * LINE_H, LCD_COLOR_BLACK, txt);

    Fmt(txt, sizeof(txt), "Kc %.2f Ti %.4f Td %.5f min", PID_KC, PID_TI_MIN, PID_TD_MIN);
    LcdLine(PANEL_Y + 5u * LINE_H, LCD_COLOR_DARKGRAY, txt);
}

static void GuiDrawTime(const PlantData_t *d)
{
    char txt[20];

    Fmt(txt, sizeof(txt), "TIME: %02u:%02u:%02u", d->hh, d->mm, d->ss);
    BSP_LCD_SetFont(&Font16);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetTextColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_DisplayStringAt(0u, TIME_Y, (uint8_t *)txt, CENTER_MODE);
}

void GuiTask(void *p_arg)
{
  OS_ERR       os_err;
  PlantData_t  d;
  uint32_t     last_sample = 0u;
  uint8_t      last_ss     = 0xFFu;
  uint8_t      last_mode   = 0xFFu;
  uint32_t     last_values = 0u;           /* sample number of the last numbers update            */
  uint8_t      first = 1u;
  uint8_t      last_scale = 0xFFu;
  uint8_t      last_pmode = 0xFFu;
  float        last_sp   = -1.0f;

  (void)p_arg;

  GuiDrawSplash();                                          /* names for 3 s after a reset;        */
  OSTimeDlyHMSM(0u, 0u, SPLASH_TIME_S, 0u,                  /* the control tasks keep running      */
                OS_OPT_TIME_HMSM_STRICT, &os_err);
  GuiDrawStatic();

  while (DEF_TRUE)
  {
      DataLock();
      d = g_data;                                             /* work on a snapshot                  */
      DataUnlock();

      /* graph scale ('z' key): redraw the labels and restart the plot */
      if (d.scale != last_scale) {
          last_scale = d.scale;
          GuiSetScale(d.scale);
      }

      /* setpoint or mode changed: restart the plot at the left edge so the whole */
      /* response (overshoot and oscillation) is on the screen                    */
      if ((d.sp_volt != last_sp) || (d.mode != last_pmode)) {
          if (last_pmode != 0xFFu) {                          /* not on the very first pass          */
              GuiRestartPlot();
          }
          last_sp    = d.sp_volt;
          last_pmode = d.mode;
          first      = 1u;                                    /* refresh the numbers now too         */
      }

      /* live waveform: one point per new plant sample */
      if (d.sample_n != last_sample) {
          last_sample = d.sample_n;

          GuiAddPoint(d.pv, d.sp_volt);
      }

      /* mode: shown as soon as it changes */
      if (d.mode != last_mode) {
          last_mode = d.mode;
          GuiDrawMode(d.mode);
      }

      /* numbers: every 5 s (25 samples), as the lab manual specifies */
      if (first || (d.sample_n - last_values) >= (5000u / SAMPLE_TIME_MS)) {
          last_values = d.sample_n;
          first = 0u;
          GuiDrawValues(&d);
      }

      /* running clock */
      if (d.ss != last_ss) {
          last_ss = d.ss;
          GuiDrawTime(&d);
      }

      OSTimeDlyHMSM(0u, 0u, 0u, 50u,
                    OS_OPT_TIME_HMSM_STRICT,
                    &os_err);
  }
}


/**********************************************************************************************************
*                                    MANAGEMENT INFORMATION TASK
*
* Description : Prints one line per sample to TeraTerm (input and output voltage, setpoint, mode,
*               measured sample period). Signalled by the PID task after every sample. It has the
*               lowest priority, so a slow or stalled USB link can never delay the control loop.
*               Tip: TeraTerm > File > Log... saves these lines to a file you can plot for the report.
*********************************************************************************************************
*/

static void MgmtTask(void *p_arg)
{
    OS_ERR       os_err;
    CPU_TS       ts;
    PlantData_t  d;

    (void)p_arg;

    PrintHelp();

    while (DEF_TRUE) {
        OSTaskSemPend(0, OS_OPT_PEND_BLOCKING, &ts, &os_err);

        DataLock();
        d = g_data;
        DataUnlock();

        if (!d.log_on) {
            continue;
        }

        UsbPrintf("%8.1f s | %-6s | Vref %6.3f V (%5.1f C) | Vin %7.3f V | Vout %6.3f V (%5.1f C) | dt %3lu ms\r\n",
                  d.sample_n * TS_SEC,
                  (d.mode == MODE_AUTO) ? "AUTO" : "MANUAL",
                  d.sp_volt, d.sp_temp,
                  d.mv,
                  d.pv, VoltageToTemp(d.pv),
                  (unsigned long)d.period_ms);
    }
}


/**********************************************************************************************************
*
*                                         HELPER FUNCTIONS
*
*********************************************************************************************************
*/

static void DataLock(void)
{
    OS_ERR  os_err;
    CPU_TS  ts;

    OSMutexPend(&DataMutex, 0, OS_OPT_PEND_BLOCKING, &ts, &os_err);
}

static void DataUnlock(void)
{
    OS_ERR  os_err;

    OSMutexPost(&DataMutex, OS_OPT_POST_NONE, &os_err);
}

/* Change the mode. Call with DataMutex held. Switching AUTO -> MANUAL starts the manual output     */
/* at the current controller output, so that direction is bumpless too.                             */
static void SetMode(uint8_t mode)
{
    if (mode == g_data.mode) {
        return;
    }
    if (mode == MODE_MANUAL) {
        g_data.manual_out = g_data.mv;
        BSP_LED_On(LED_AUTO);                 /* = LED OFF: bsp_led.c On/Off are swapped on DISC1 */
    } else {
        BSP_LED_Off(LED_AUTO);                /* = LED ON                                          */
    }
    g_data.mode = mode;
}

/* Sends a buffer over the USB virtual COM port and waits until it has gone out, so the buffer can  */
/* be reused. Gives up (drops the text) if the board is not connected or nobody reads the port.     */
static void UsbSend(uint8_t *buf, uint16_t len)
{
    OS_ERR                   os_err;
    USBD_CDC_HandleTypeDef  *hcdc;
    uint32_t                 wait;
    uint16_t                 part;

    while (len > 0u) {
        if ((hUsbDeviceHS.dev_state != USBD_STATE_CONFIGURED) || (hUsbDeviceHS.pClassData == 0)) {
            return;                                           /* USB cable / port not ready          */
        }
        hcdc = (USBD_CDC_HandleTypeDef *)hUsbDeviceHS.pClassData;

        /* A transfer that is an exact multiple of 64 bytes can sit in the PC until more data      */
        /* arrives, so send such a block as two parts.                                              */
        part = len;
        if ((part % 64u) == 0u) {
            part--;
        }

        for (wait = 0u; CDC_Transmit_HS(buf, part) == USBD_BUSY; wait++) {
            if (wait > 50u) return;                           /* port not being read: drop the text  */
            OSTimeDly(1u, OS_OPT_TIME_DLY, &os_err);
        }
        for (wait = 0u; hcdc->TxState != 0u; wait++) {        /* wait until this part has been sent  */
            if (wait > 50u) return;
            OSTimeDly(1u, OS_OPT_TIME_DLY, &os_err);
        }
        buf += part;
        len -= part;
    }
}

/* printf to TeraTerm, safe to call from any task (one task at a time owns the port). */
static void UsbPrintf(const char *fmt, ...)
{
    static char  buf[192];
    OS_ERR       os_err;
    CPU_TS       ts;
    va_list      ap;
    int          n;

    OSMutexPend(&PrintMutex, 0, OS_OPT_PEND_BLOCKING, &ts, &os_err);

    va_start(ap, fmt);
    n = VFmt(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n > 0) {
        if (n > (int)sizeof(buf) - 1) {
            n = (int)sizeof(buf) - 1;
        }
        UsbSend((uint8_t *)buf, (uint16_t)n);
    }

    OSMutexPost(&PrintMutex, OS_OPT_POST_NONE, &os_err);
}

/* Text formatting for every task. newlib-nano's printf family is not thread safe: formatting a    */
/* float uses shared C-library state (and malloc), so two tasks formatting at the same moment can   */
/* corrupt it. Every snprintf in this file goes through here, one task at a time.                   */
static int VFmt(char *buf, size_t size, const char *fmt, va_list ap)
{
    OS_ERR  os_err;
    CPU_TS  ts;
    int     n;

    OSMutexPend(&FmtMutex, 0, OS_OPT_PEND_BLOCKING, &ts, &os_err);
    n = vsnprintf(buf, size, fmt, ap);
    OSMutexPost(&FmtMutex, OS_OPT_POST_NONE, &os_err);
    return n;
}

static int Fmt(char *buf, size_t size, const char *fmt, ...)
{
    va_list  ap;
    int      n;

    va_start(ap, fmt);
    n = VFmt(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

static void PrintHelp(void)
{
    UsbPrintf("\r\n--- ENGG4420 Lab 3: Hot Air Plant PID control (uC/OS-III) ---\r\n");
    UsbPrintf(" ZN PID: Kc = %.2f, Ti = %.4f min, Td = %.5f min  ->  Kp = %.3f, Ki = %.3f, Kd = %.3f, Ts = %u ms\r\n",
              PID_KC, PID_TI_MIN, PID_TD_MIN, PID_KP, PID_KI, PID_KD, (unsigned)SAMPLE_TIME_MS);
    UsbPrintf("  1 / 2 : setpoint +%.0f C / -%.0f C\r\n", SP_STEP_C, SP_STEP_C);
    UsbPrintf("  3 / 4 : manual output +%.1f V / -%.1f V (MANUAL mode)\r\n", MANUAL_STEP_V, MANUAL_STEP_V);
    UsbPrintf("  a / m : AUTO / MANUAL (or press the blue button)\r\n");
    UsbPrintf("  p     : pause / resume the data stream\r\n");
    UsbPrintf("  z     : graph scale AUTO (14 s) / 3-6 V (14 s) / 0-10 V (42 s)\r\n");
    UsbPrintf("  h     : this help\r\n\r\n");
}


/*
 * Lab 1 & 2 temp/voltage relationship
 * using polynomial order 2
 */

static float TempToVoltage(float temp){
	return -0.0015*pow(temp,2) + 0.3319*temp - 6.9173;
}

static float VoltageToTemp(float volt){
	return 0.3053*pow(volt,2) + 2.2602*volt + 25.287;
}




/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{

  RCC_OscInitTypeDef RCC_OscInitStruct;
  RCC_ClkInitTypeDef RCC_ClkInitStruct;

    /**Configure the main internal regulator output voltage
    */
  __HAL_RCC_PWR_CLK_ENABLE();

  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /**Initializes the CPU, AHB and APB busses clocks
    */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

    /**Initializes the CPU, AHB and APB busses clocks
    */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    _Error_Handler(__FILE__, __LINE__);
  }

#if 0
  /**Configure the Systick interrupt time
    */
  HAL_SYSTICK_Config(HAL_RCC_GetHCLKFreq()/1000);

    /**Configure the Systick
    */
  HAL_SYSTICK_CLKSourceConfig(SYSTICK_CLKSOURCE_HCLK);

  /* SysTick_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(SysTick_IRQn, 0, 0);
#endif
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  file: The file name as string.
  * @param  line: The line in file as a number.
  * @retval None
  */
void _Error_Handler(char *file, int line)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  while(1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/**
  * @}
  */
#define USE_VCP 1
#define USE_MYMUTEX 0
#if USE_VCP
#ifdef __GNUC__
/* With GCC/RAISONANCE, small printf (option LD Linker->Libraries->Small printf
set to 'Yes') calls __io_putchar() */
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
int __io_putchar(int ch);
int _write(int file,char *ptr, int len)
{
 int DataIdx;
#if USE_MYMUTEX
 static	OS_MUTEX           MyMutex;
 OS_ERR  os_err;
 CPU_TS  ts;
		// use mutex to protect VCP access
		OSMutexPend((OS_MUTEX *)&MyMutex,
				  (OS_TICK   )0,
				  (OS_OPT    )OS_OPT_PEND_BLOCKING,
				  (CPU_TS   *)&ts,
				  (OS_ERR   *)&os_err);
#endif
 for(DataIdx= 0; DataIdx< len; DataIdx++)
 {
 __io_putchar(*ptr++);
 }
#if USE_MYMUTEX
		OSMutexPost((OS_MUTEX *)&MyMutex,
				  (OS_OPT    )OS_OPT_POST_NONE,
				  (OS_ERR   *)&os_err);
#endif
 return len;
}
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif /* __GNUC__ */

PUTCHAR_PROTOTYPE
{
	while(CDC_Transmit_HS((uint8_t *)&ch, 1) != USBD_OK);
	return ch;
}

#else
#ifdef __GNUC__
int _write(int32_t file, uint8_t *ptr, int32_t len)
{
	/* Implement your write code here, this is used by puts and printf for example */
	/* return len; */
	int i;
	for(i=0; i<len; i++)
		ITM_SendChar(*ptr++);
	return len;
}
#endif
volatile int32_t ITM_RxBuffer = ITM_RXBUFFER_EMPTY;

int fputc(int ch, FILE *f) {
  return (ITM_SendChar(ch));
}

int fgetc(FILE *f) {                /* blocking */
  while (ITM_CheckChar() != 1);
  return (ITM_ReceiveChar());
}

#endif



/*
 * Minimal system call stubs for newlib (printf/snprintf pull these in).
 * Without them the linker prints "_close is not implemented and will always fail" etc.,
 * which STM32CubeIDE reports as build errors even though the .elf is built.
 * _write is defined above (USB virtual COM port).
 */
#include <sys/stat.h>
#include <errno.h>

int _close(int file)                    { (void)file; return -1; }
int _fstat(int file, struct stat *st)   { (void)file; st->st_mode = S_IFCHR; return 0; }
int _isatty(int file)                   { (void)file; return 1; }
int _lseek(int file, int ptr, int dir)  { (void)file; (void)ptr; (void)dir; return 0; }
int _read(int file, char *ptr, int len) { (void)file; (void)ptr; (void)len; return 0; }
int _getpid(void)                       { return 1; }
int _kill(int pid, int sig)             { (void)pid; (void)sig; errno = EINVAL; return -1; }

/******END OF FILE****/
