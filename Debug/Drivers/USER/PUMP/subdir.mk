################################################################################
# 自动生成的文件。不要编辑！
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# 将这些工具调用的输入和输出添加到构建变量 
C_SRCS += \
../Drivers/USER/PUMP/clpl_pump.c 

OBJS += \
./Drivers/USER/PUMP/clpl_pump.o 

C_DEPS += \
./Drivers/USER/PUMP/clpl_pump.d 


# 每个子目录必须为构建它所贡献的源提供规则
Drivers/USER/PUMP/%.o Drivers/USER/PUMP/%.su Drivers/USER/PUMP/%.cyclo: ../Drivers/USER/PUMP/%.c Drivers/USER/PUMP/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G474xx -c -I../Core/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-USER-2f-PUMP

clean-Drivers-2f-USER-2f-PUMP:
	-$(RM) ./Drivers/USER/PUMP/clpl_pump.cyclo ./Drivers/USER/PUMP/clpl_pump.d ./Drivers/USER/PUMP/clpl_pump.o ./Drivers/USER/PUMP/clpl_pump.su

.PHONY: clean-Drivers-2f-USER-2f-PUMP

