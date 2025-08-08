################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/USER/clpl_usart.c 

OBJS += \
./Drivers/USER/clpl_usart.o 

C_DEPS += \
./Drivers/USER/clpl_usart.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/USER/%.o Drivers/USER/%.su Drivers/USER/%.cyclo: ../Drivers/USER/%.c Drivers/USER/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G474xx -c -I../Core/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-USER

clean-Drivers-2f-USER:
	-$(RM) ./Drivers/USER/clpl_usart.cyclo ./Drivers/USER/clpl_usart.d ./Drivers/USER/clpl_usart.o ./Drivers/USER/clpl_usart.su

.PHONY: clean-Drivers-2f-USER

