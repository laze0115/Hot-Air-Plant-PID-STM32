################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_cfg_app.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_core.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_dbg.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_flag.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mem.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mon.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_msg.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mutex.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_prio.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_q.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_sem.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_stat.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_task.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tick.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_time.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tmr.c \
../Middlewares/Third_Party/Micrium/uCOS-III/Source/os_var.c 

OBJS += \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_cfg_app.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_core.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_dbg.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_flag.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mem.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mon.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_msg.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mutex.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_prio.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_q.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_sem.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_stat.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_task.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tick.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_time.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tmr.o \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_var.o 

C_DEPS += \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_cfg_app.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_core.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_dbg.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_flag.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mem.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mon.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_msg.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mutex.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_prio.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_q.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_sem.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_stat.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_task.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tick.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_time.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tmr.d \
./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_var.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/Third_Party/Micrium/uCOS-III/Source/%.o Middlewares/Third_Party/Micrium/uCOS-III/Source/%.su: ../Middlewares/Third_Party/Micrium/uCOS-III/Source/%.c Middlewares/Third_Party/Micrium/uCOS-III/Source/subdir.mk
	arm-none-eabi-gcc -c "$<" -mcpu=cortex-m4 -std=gnu11 -g3 '-D__weak=__attribute__((weak))' '-D__packed=__attribute__((__packed__))' -DUSE_HAL_DRIVER -DSTM32F429xx -c -I../Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/Micrium/uC-CPU -I../Middlewares/Third_Party/Micrium/uC-CPU/ARM-Cortex-M4/GNU -I../Middlewares/Third_Party/Micrium/uC-LIB -I../Middlewares/Third_Party/Micrium/uCOS-III/Ports/ARM-Cortex-M/ARMv7-M/GNU -I../Middlewares/Third_Party/Micrium/uCOS-III/Source -I../Middlewares/Third_Party/Micrium/uC-BSP -I../Middlewares/Third_Party/Micrium/uC-BSP/STM32F429I-Discovery -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Middlewares-2f-Third_Party-2f-Micrium-2f-uCOS-2d-III-2f-Source

clean-Middlewares-2f-Third_Party-2f-Micrium-2f-uCOS-2d-III-2f-Source:
	-$(RM) ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_cfg_app.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_cfg_app.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_cfg_app.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_core.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_core.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_core.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_dbg.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_dbg.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_dbg.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_flag.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_flag.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_flag.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mem.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mem.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mem.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mon.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mon.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mon.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_msg.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_msg.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_msg.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mutex.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mutex.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_mutex.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_prio.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_prio.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_prio.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_q.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_q.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_q.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_sem.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_sem.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_sem.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_stat.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_stat.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_stat.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_task.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_task.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_task.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tick.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tick.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tick.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_time.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_time.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_time.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tmr.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tmr.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_tmr.su ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_var.d ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_var.o ./Middlewares/Third_Party/Micrium/uCOS-III/Source/os_var.su

.PHONY: clean-Middlewares-2f-Third_Party-2f-Micrium-2f-uCOS-2d-III-2f-Source

