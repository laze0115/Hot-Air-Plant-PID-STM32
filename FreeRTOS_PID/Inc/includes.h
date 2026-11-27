/**
  ******************************************************************************
  * @file           : includes.h
  * @brief          : support file for ENGG4420 Labs
  * @author         : Kevin Dong created June 29th, 2018
  ******************************************************************************
  */

#include "usbd_cdc_if.h"
#include "stdio.h"
#include "math.h"
#include "stm32f429i_discovery.h"
#include "stm32f429i_discovery_lcd.h"
#include "i2c.h"
#include "spi.h"
#include "fmc.h"
#include "dma2d.h"
#include "ltdc.h"

// FreeRTOS kernel (replaces the Micrium uC/OS-III, uC/CPU, uC/LIB and uC/BSP headers)
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "app_cfg.h"
