################################################################################
# 自动生成的文件。不要编辑！
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

-include ../makefile.init

RM := rm -rf

# 此处定义了参与生成的所有源
-include sources.mk
-include Drivers/USER/WARN/subdir.mk
-include Drivers/USER/USART/subdir.mk
-include Drivers/USER/PUMP/subdir.mk
-include Drivers/USER/Cloud_Console/subdir.mk
-include Drivers/STM32G4xx_HAL_Driver/Src/subdir.mk
-include Core/Startup/subdir.mk
-include Core/Src/subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

OPTIONAL_TOOL_DEPS := \
$(wildcard ../makefile.defs) \
$(wildcard ../makefile.init) \
$(wildcard ../makefile.targets) \


BUILD_ARTIFACT_NAME := G474_DTU_SUCCESSv12v4.4
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# 将这些工具调用的输入和输出添加到构建变量 
EXECUTABLES += \
G474_DTU_SUCCESSv12v4.4.elf \

MAP_FILES += \
G474_DTU_SUCCESSv12v4.4.map \

SIZE_OUTPUT += \
default.size.stdout \

OBJDUMP_LIST += \
G474_DTU_SUCCESSv12v4.4.list \


# 所有目标
all: main-build

# 主构建目标
main-build: G474_DTU_SUCCESSv12v4.4.elf secondary-outputs

# 工具调用
G474_DTU_SUCCESSv12v4.4.elf G474_DTU_SUCCESSv12v4.4.map: $(OBJS) $(USER_OBJS) D:\Users\Lenovo\STM32CubeIDE\4\G474_DTU_SUCCESSv12v4.4\STM32G474RETX_FLASH.ld makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-gcc -o "G474_DTU_SUCCESSv12v4.4.elf" @"objects.list" $(USER_OBJS) $(LIBS) -mcpu=cortex-m4 -T"D:\Users\Lenovo\STM32CubeIDE\4\G474_DTU_SUCCESSv12v4.4\STM32G474RETX_FLASH.ld" --specs=nosys.specs -Wl,-Map="G474_DTU_SUCCESSv12v4.4.map" -Wl,--gc-sections -static --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -u _printf_float -u _scanf_float -Wl,--start-group -lc -lm -Wl,--end-group
	@echo '已结束构建目标： $@'
	@echo ' '

default.size.stdout: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-size  $(EXECUTABLES)
	@echo '已结束构建： $@'
	@echo ' '

G474_DTU_SUCCESSv12v4.4.list: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objdump -h -S $(EXECUTABLES) > "G474_DTU_SUCCESSv12v4.4.list"
	@echo '已结束构建： $@'
	@echo ' '

# 其他目标
clean:
	-$(RM) G474_DTU_SUCCESSv12v4.4.elf G474_DTU_SUCCESSv12v4.4.list G474_DTU_SUCCESSv12v4.4.map default.size.stdout
	-@echo ' '

secondary-outputs: $(SIZE_OUTPUT) $(OBJDUMP_LIST)

fail-specified-linker-script-missing:
	@echo 'Error: Cannot find the specified linker script. Check the linker settings in the build configuration.'
	@exit 2

warn-no-linker-script-specified:
	@echo 'Warning: No linker script specified. Check the linker settings in the build configuration.'

.PHONY: all clean dependents main-build fail-specified-linker-script-missing warn-no-linker-script-specified

-include ../makefile.targets
