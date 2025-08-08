#include "clpl_warning.h"


//预警控制
void Warning_Control_Open(void)
{
		HAL_GPIO_WritePin(SG_GPIO_Port, SG_Pin, GPIO_PIN_RESET);

}
void Warning_Control_Close(void)
{
		HAL_GPIO_WritePin(SG_GPIO_Port, SG_Pin, GPIO_PIN_SET);
}


//风扇控制(搞电平有效)

void FAN1_Control_Open(void)
{
		HAL_GPIO_WritePin(FAN1_GPIO_Port, FAN1_Pin, GPIO_PIN_SET);

}
void FAN1_Control_Close(void)
{
		HAL_GPIO_WritePin(FAN1_GPIO_Port, FAN1_Pin, GPIO_PIN_RESET);
}

void FAN2_Control_Open(void)
{
		HAL_GPIO_WritePin(FAN2_GPIO_Port, FAN2_Pin, GPIO_PIN_SET);

}
void FAN2_Control_Close(void)
{
		HAL_GPIO_WritePin(FAN2_GPIO_Port, FAN2_Pin, GPIO_PIN_RESET);
}
