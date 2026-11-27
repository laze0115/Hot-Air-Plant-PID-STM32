################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (10.3-2021.10)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middlewares/Third_Party/Micrium/uC-BSP/bsp_clk.c \
../Middlewares/Third_Party/Micrium/uC-BSP/bsp_cpu.c \
../Middlewares/Third_Party/Micrium/uC-BSP/bsp_int_armv7m.c \
../Middlewares/Third_Party/Micrium/uC-BSP/bsp_led.c \
../Middlewares/Third_Party/Micrium/uC-BSP/bsp_os.c 

OBJS += \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_clk.o \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_cpu.o \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_int_armv7m.o \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_led.o \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_os.o 

C_DEPS += \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_clk.d \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_cpu.d \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_int_armv7m.d \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_led.d \
./Middlewares/Third_Party/Micrium/uC-BSP/bsp_os.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/Third_Party/Micrium/uC-BSP/%.o Middlewares/Third_Party/Micrium/uC-BSP/%.su: ../Middlewares/Third_Party/Micrium/uC-BSP/%.c Middlewares/Third_Party/Micrium/uC-BSP/subdir.mk
	arm-none-eabi-gcc -c "$<" -mcpu=cortex-m4 -std=gnu11 -g3 '-D__weak=__attribute__((weak))' '-D__packed=__attribute__((__packed__))' -DUSE_HAL_DRIVER -DSTM32F429xx -c -I../Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/Micrium/uC-CPU -I../Middlewares/Third_Party/Micrium/uC-CPU/ARM-Cortex-M4/GNU -I../Middlewares/Third_Party/Micrium/uC-LIB -I../Middlewares/Third_Party/Micrium/uCOS-III/Ports/ARM-Cortex-M/ARMv7-M/GNU -I../Middlewares/Third_Party/Micrium/uCOS-III/Source -I../Middlewares/Third_Party/Micrium/uC-BSP -I../Middlewares/Third_Party/Micrium/uC-BSP/STM32F429I-Discovery -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Middlewares-2f-Third_Party-2f-Micrium-2f-uC-2d-BSP

clean-Middlewares-2f-Third_Party-2f-Micrium-2f-uC-2d-BSP:
	-$(RM) ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_clk.d ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_clk.o ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_clk.su ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_cpu.d ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_cpu.o ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_cpu.su ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_int_armv7m.d ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_int_armv7m.o ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_int_armv7m.su ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_led.d ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_led.o ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_led.su ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_os.d ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_os.o ./Middlewares/Third_Party/Micrium/uC-BSP/bsp_os.su

.PHONY: clean-Middlewares-2f-Third_Party-2f-Micrium-2f-uC-2d-BSP

