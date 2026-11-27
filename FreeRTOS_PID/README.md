Hot Air Plant PID - FreeRTOS version
Author: Lara Ezzeddine

WHAT DIFFERS FROM THE uC/OS-III PROJECT
  Middlewares/Third_Party/FreeRTOS  FreeRTOS kernel V10.6.2 (GCC/ARM_CM4F port, heap_4), included
  Inc/FreeRTOSConfig.h              kernel settings (1 kHz tick, 40 KB heap, MAX_SYSCALL priority 5)
  Inc/app_cfg.h, Inc/includes.h     priorities (FreeRTOS numbering: higher = more urgent)
  Src/main.c                        same application, kernel calls ported to FreeRTOS
  Src/stm32f4xx_it.c                SysTick drives the FreeRTOS tick
  Src/usbd_cdc_if.c                 USB receive posts keys with xQueueSendFromISR
  startup/startup_stm32f429xx.s     PendSV/SysTick vector names
  Micrium folder removed; LCD BSP moved to Drivers/BSP/STM32F429I-Discovery.
  If both LEDs light solid, a FreeRTOS hook fired (stack overflow, out of heap or assert).

OPEN IN STM32CubeIDE
  1. File > Import > General > Existing Projects into Workspace.
  2. Choose "Select archive file", pick this zip, tick the project, Finish.
  3. Project > Build Project (Debug). It builds with 0 errors and 0 warnings.
  4. Run > Run (or Debug, then Resume) with the board on the ST-LINK USB port.

  Prebuilt/ holds an .elf already built from this source, if you only want to flash.
  STM32CubeProgrammer can load it directly.

TERATERM
  Plug the second micro-USB (USB OTG / user port) into the PC, open the new
  COM port in TeraTerm (any baud rate, since it is USB CDC). Press h for help.

KEYS (single key, no Enter)
  1 / 2   setpoint -1 / +1 C
  3 / 4   manual output -0.5 / +0.5 V
  a / m   Auto / Manual
  z       graph scale (AUTO, 3-6 V, 0-10 V)
  p       pause / resume the log
  h       help
  Blue user button toggles Auto/Manual. LED4 (red) = Auto.

CONTROLLER
  Ziegler-Nichols PID from Lab 1: Kc 5.4, Ti 0.0095 min, Td 0.00238 min
  (Kp 5.4, Ki 1.895, Kd 3.856 at Ts = 0.2 s). Output limited to +/-10 V.

