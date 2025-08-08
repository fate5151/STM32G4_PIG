#include "clpl_pump.h"
//水泵控制
void Pump_Control_Open(void)
{
		HAL_GPIO_WritePin(PUMP_INA_GPIO_Port, PUMP_INA_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(PUMP_INB_GPIO_Port, PUMP_INB_Pin, GPIO_PIN_RESET);

}
void Pump_Control_Close(void)
{
		HAL_GPIO_WritePin(PUMP_INA_GPIO_Port, PUMP_INA_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(PUMP_INB_GPIO_Port, PUMP_INB_Pin, GPIO_PIN_RESET);

}
