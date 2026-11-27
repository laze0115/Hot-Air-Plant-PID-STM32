# Hot Air Plant PID Control on STM32F429I-DISC1

Author: Lara Ezzeddine

A PID temperature controller for a simulated hot air plant, running on the STM32F429I-DISC1 board (STM32F429ZI). The same control application is implemented on two real-time operating systems so they can be compared side by side:

- **uC/OS-III** (Micrium) version
- **FreeRTOS** version

Both versions have the same eight tasks, the same controller and plant model, the same LCD layout, and the same TeraTerm commands. The differences are in the RTOS API calls and in how task priorities are numbered.

## Features

- Discrete PID controller (Kp, Ki, Kd) running every 200 ms, output limited to ±10 V with anti-windup
- Simulated first-order hot air plant (K = 1.2528, tau = 2 s, Ts = 0.2 s), updated every 200 ms
- AUTO and MANUAL modes, with bumpless transfer from MANUAL to AUTO
- Mode toggle from the keyboard or the blue user button
- LCD display with a live graph of process value (Vout) and setpoint (Vref), a settings panel, and a running clock
- Selectable graph scale: AUTO, 3-6 V, or 0-10 V
- Real-time data log over the USB CDC virtual COM port (TeraTerm)
- Heartbeat LED and AUTO mode indicator LED

## Hardware and Software Requirements

- STM32F429I-DISC1 discovery board
- Two micro-USB cables:
  - ST-LINK USB (programming and power)
  - USB OTG port (virtual COM port for TeraTerm)
- STM32CubeIDE (or Atollic TrueSTUDIO, which the project files were created with)
- STM32CubeProgrammer (only needed to flash the prebuilt `.elf`)
- TeraTerm or any other serial terminal

## Repository Layout

The repository contains two projects with the same structure:

- `uCOS3_PID/`: uC/OS-III version
- `FreeRTOS_PID/`: FreeRTOS version

Each project contains:

- `Src/`: application and generated source code (`main.c` holds the application logic)
- `Inc/`: headers (`app_cfg.h` holds task priorities and stack sizes)
- `Drivers/`: STM32 HAL, CMSIS, and board support package (BSP) drivers
- `Middlewares/`: USB device library and the RTOS source (uC/OS-III or FreeRTOS)
- `Utilities/Fonts/`: LCD fonts
- `startup/`: startup assembly file
- `Prebuilt/`: `.elf` file built from this source
- `STM32F429ZI_FLASH.ld`: linker script
- `.project`, `.cproject`, `.launch`: STM32CubeIDE project and debug configuration

The FreeRTOS version also includes `Inc/FreeRTOSConfig.h`.

## Controller

- **Setpoint:** 40 °C at start-up, adjustable from 25 °C to 70 °C
- **Gains:** tuned with the Ziegler-Nichols closed-loop method (Ku = 9, Pu = 0.0190 min)
  - Kc = 5.4, Ti = 0.0095 min, Td = 0.00238 min
  - Kp = 5.4, Ki = 1.895, Kd = 3.856 at Ts = 0.2 s
- **Derivative:** acts on the measurement rather than the error, which avoids a derivative kick when the setpoint changes
- **Output Limits:** ±10 V; the integral is held while the output is saturated (anti-windup)
- **MANUAL Mode:** the operator sets the output in 0.5 V steps. Switching to AUTO starts the PID from the current output.

## Task Structure

| Task    | uC/OS-III priority | FreeRTOS priority | Role                                                        |
|---------|--------------------|-------------------|-------------------------------------------------------------|
| Startup | 2                  | 9                 | Creates all tasks, then blinks the heartbeat LED every second |
| PID     | 3                  | 8                 | Runs once per 200 ms sample and computes the controller output |
| Plant   | 4                  | 7                 | Updates the simulated plant every 200 ms and signals the PID task |
| Clock   | 5                  | 6                 | Running HH:MM:SS clock, updated every 1 s                    |
| Comm    | 6                  | 5                 | Handles keyboard commands from TeraTerm                     |
| Button  | 7                  | 4                 | Polls the blue user button every 20 ms                      |
| GUI     | 8                  | 3                 | Draws the LCD (the only task that does)                     |
| Mgmt    | 9                  | 2                 | Prints the data log to TeraTerm                             |

uC/OS-III treats a lower number as higher priority. FreeRTOS treats a higher number as higher priority. The idle task is the lowest priority in both.

**Data Flow:**

- The Plant task computes the new process value and signals the PID task with a semaphore.
- The PID task computes the new output and notifies the Mgmt task to log the sample.
- All shared state lives in one structure, guarded by a mutex.
- The USB receive interrupt pushes each keystroke into a message queue, which the Comm task reads.
- A separate mutex serializes access to the USB serial port.

## Differences Between the 2 Versions

| Item                     | uC/OS-III                              | FreeRTOS                                  |
|--------------------------|----------------------------------------|-------------------------------------------|
| Priority Numbering       | Lower number = higher priority         | Higher number = higher priority           |
| Stack Sizes              | 32-bit words                           | 32-bit words                              |
| Periodic Delays          | `OSTimeDly` with periodic option       | `xTaskDelayUntil`                         |
| Plant to PID Signal      | Semaphore                              | Binary semaphore                          |
| PID to Mgmt Signal       | Task semaphore                         | Task notification                         |
| Kernel Memory            | Static task control blocks and stacks  | Heap (`heap_4`, 40 KB)                    |
| Tick Rate                | 1 kHz                                  | 1 kHz                                     |

## Building and Running

1. Import the project into STM32CubeIDE: **File > Import > General > Existing Projects into Workspace**. Select the project folder (`uCOS3_VCP` or `FreeRTOS_VCP`) and click **Finish**.
2. Build with **Project > Build Project** (Debug configuration).
3. Connect the board with the ST-LINK USB port.
4. Run with **Run > Run** (or **Debug**, then resume).

To flash without building, load the `.elf` from `Prebuilt/` in STM32CubeProgrammer.

## Operating the Program

1. Connect the USB OTG port to the PC. A new COM port appears.
2. Open the COM port in TeraTerm. The baud rate does not matter because the connection is USB CDC.
3. Press `h` for help.

**Keyboard Commands** (single key, no Enter):

| Key         | Action                                              |
|-------------|-----------------------------------------------------|
| `1` / `2`   | Setpoint +1 °C / −1 °C                              |
| `3` / `4`   | Manual output +0.5 V / −0.5 V                       |
| `a` / `m`   | AUTO / MANUAL                                       |
| `z`         | Graph scale: AUTO → 3-6 V → 0-10 V                  |
| `p`         | Pause / resume the data stream                      |
| `h`         | Help                                                |
| Blue button | Toggle AUTO / MANUAL                                |

**LEDs:**

- LD3 (green): heartbeat
- LD4 (red): on in AUTO mode, off in MANUAL mode

**LCD:** the graph shows Vout (blue) and Vref (red) over time. The full scale shows 42 s per screen, and the zoomed 3-6 V scale shows 14 s per screen. The panel below the graph shows the mode, setpoint, outputs, sample time, and gains.

## Third-Party Code

- **STM32F4xx HAL, CMSIS, BSP drivers, and USB Device Library:** STMicroelectronics
- **uC/OS-III, uC/CPU, uC/LIB, and uC/BSP:** Micrium
- **FreeRTOS kernel:** MIT license
- **LCD fonts:** STMicroelectronics

Each file keeps its original license header. See those headers for the terms that apply.