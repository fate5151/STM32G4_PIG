################################################################################
# 自动生成的文件。不要编辑！
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# 将这些工具调用的输入和输出添加到构建变量 
C_SRCS += \
../Drivers/USER/WARN/clpl_warning.c 

OBJS += \
./Drivers/USER/WARN/clpl_warning.o 

C_DEPS += \
./Drivers/USER/WARN/clpl_warning.d 


# 每个子目录必须为构建它所贡献的源提供规则
Drivers/USER/WARN/%.o Drivers/USER/WARN/%.su Drivers/USER/WARN/%.cyclo: ../Drivers/USER/WARN/%.c Drivers/USER/WARN/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G474xx -c -I../Core/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-USER-2f-WARN

clean-Drivers-2f-USER-2f-WARN:
	-$(RM) ./Drivers/USER/WARN/clpl_warning.cyclo ./Drivers/USER/WARN/clpl_warning.d ./Drivers/USER/WARN/clpl_warning.o ./Drivers/USER/WARN/clpl_warning.su

.PHONY: clean-Drivers-2f-USER-2f-WARN

