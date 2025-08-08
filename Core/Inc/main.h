/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "dma.h"
#include "usart.h"
#include "dtu.h"
#include "gpio.h"
#include "tim.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
// 声明全局变量
extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern DMA_HandleTypeDef hdma_usart2_rx;
extern DMA_HandleTypeDef hdma_usart3_rx;

extern TIM_HandleTypeDef htim7;

typedef struct {
    uint16_t m;
    uint16_t n;
} Point;

extern Point PointA;
extern Point PointB;
//猪、粪便的数量
typedef struct {
    uint16_t pig;
    uint16_t fae;
} Number;

extern  Number Clpl_number;
//归位状态标志——'0'归位
extern uint8_t Homing_Mark;
// 角度计算状态
extern uint8_t angle_calculation_requested;
// PUMP状态
extern uint8_t PUMP_requested;
//错误报警标志
extern uint8_t Warning_Mark;
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define FAN1_Pin GPIO_PIN_2
#define FAN1_GPIO_Port GPIOC
#define FAN2_Pin GPIO_PIN_3
#define FAN2_GPIO_Port GPIOC
#define PUMP_INA_Pin GPIO_PIN_4
#define PUMP_INA_GPIO_Port GPIOA
#define PUMP_INB_Pin GPIO_PIN_5
#define PUMP_INB_GPIO_Port GPIOA
#define SG_Pin GPIO_PIN_8
#define SG_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */
#define RXBUFFER_MAXSIZE  10
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
