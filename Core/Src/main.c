/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "../../USER/USART/clpl_usart.h"
#include "../../USER/Cloud_Console/clpl_calculate_servo.h"
#include "../../USER/PUMP/clpl_pump.h"
#include "../../USER/WARN/clpl_warning.h"
#include "oled.h"
#include "dht11.h"
#include "sensor_task.h"
#include "dtu.h"
#include "mq135.h"  // 添加MQ135头文件
#include "font.h"   // 添加字体头文件
#include <stdio.h>
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DISPLAY_MODE_DHT11    0
#define DISPLAY_MODE_MQ135    1
#define DISPLAY_SWITCH_TIME  2000 // 2秒切换

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
  // 声明所需变量
  float temperature = 0, humidity = 0;
  uint32_t read_count = 0;
  uint32_t error_count = 0;
  MQ135_Data gas_data;

/* 坐标点结构体 */
Point PointA, PointB;
Number Clpl_number;

//归位状态标志——'0'归位
uint8_t Homing_Mark = 0;
// 角度计算状态
uint8_t angle_calculation_requested = 0;

// PUMP状态
uint8_t PUMP_requested = 3;

//错误报警标志
uint8_t Warning_Mark = 0;
uint8_t Fan_Mark = 0;

typedef enum {
    MODE_0 = 0,
    MODE_1,
    MODE_2,
    MODE_MAX  // 模式总数
} ThreeMode_t;


static ThreeMode_t current_mode = MODE_0;  // 当前模式变量

// 显示模式
static uint8_t display_mode = DISPLAY_MODE_DHT11;
static uint32_t last_display_switch = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/*串口通讯区*/
//预处理新数据
uint8_t Pretreat_Target(volatile uint8_t* source, uint16_t length);
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size);
// 添加错误处理
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);
// 添加DTU发送完成回调声明
void HAL_UART_TxCpltCallback_DTU(UART_HandleTypeDef *huart);
// 处理 DTU 数据包
void Process_DTU_Data(uint8_t* data, uint16_t size) {
    // 解析 DTU 数据包，或者透传到主控 / OLED / 串口2
    HAL_UART_Transmit_IT(&huart2, data, size);  // 透传查看
}

// DTU发送完成回调
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart3) {
        // DTU DMA发送完成处理 - 调用DTU模块的回调
        HAL_UART_TxCpltCallback_DTU(huart);
    }
}
void Setup_Sensor_Timer_System(void)
{
    // 初始化TIM7
    MX_TIM7_Init();

    // 初始化传感器任务
    Sensor_Task_Init();

    // 启动传感器任务
    Sensor_Task_Start();

    // 启动定时器中断
    HAL_TIM_Base_Start_IT(&htim7);

    printf("传感器定时器系统启动完成\r\n");
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim7) {
    	Sensor_Task_Handler();
    }
    // 可以添加其他定时器的处理
}



// 发送综合传感器数据到DTU
//void Send_All_Sensor_Data_To_DTU(float temperature, float humidity, MQ135_Data *gas_data, uint32_t count)
//{
//    char comprehensive_json[200];
//
//    // 构建综合JSON数据
//    int len = sprintf(comprehensive_json,
//            "attributes,{\"temperature\":%.1f,\"humidity\":%.1f,"
//            "\"co2\":%.0f,\"nh3\":%.1f,\"alcohol\":%.1f,"
//            "\"air_quality\":%d,\"quality_desc\":\"%s\","
//            "\"timestamp\":%lu}",
//            temperature, humidity,
//            gas_data->co2_ppm, gas_data->nh3_ppm, gas_data->alcohol_ppm,
//            gas_data->air_quality, MQ135_GetQualityString(gas_data->air_quality),
//            count);
//
//    // 使用统一的DTU发送接口
//    uint8_t result = DTU_Send_Custom_JSON(comprehensive_json);
//    if(result == 0) {
//        printf("发送综合传感器数据成功\r\n");
//    } else {
//        printf("发送综合传感器数据失败\r\n");
//    }
//}

// 显示传感器数据到OLED（使用现有字体系统）
void Display_Sensor_Data(float temperature, float humidity, MQ135_Data *gas_data)
{
    char line1[32], line2[32], line3[32], line4[32];

    // 检查是否需要切换显示模式
    if (HAL_GetTick() - last_display_switch > DISPLAY_SWITCH_TIME) {
        display_mode = (display_mode == DISPLAY_MODE_DHT11) ? DISPLAY_MODE_MQ135 : DISPLAY_MODE_DHT11;
        last_display_switch = HAL_GetTick();
    }

    OLED_NewFrame();

    if (display_mode == DISPLAY_MODE_DHT11) {
        // 显示温湿度数据
        sprintf(line1, "=== DHT11 ===");
        sprintf(line2, "T:%.1fC", temperature);
        sprintf(line3, "H:%.1f%%", humidity);
        sprintf(line4, "Air:%s", MQ135_GetQualityString(gas_data->air_quality));
    } else {
        // 显示气体数据
        sprintf(line1, "=== MQ135 ===");
        sprintf(line2, "CO2:%.0fppm", gas_data->co2_ppm);
        sprintf(line3, "NH3:%.1fppm", gas_data->nh3_ppm);
        sprintf(line4, "Q:%d %s", gas_data->air_quality, MQ135_GetQualityString(gas_data->air_quality));
    }

    // 使用现有的ASCII字体显示
    OLED_PrintASCIIString(0, 0, line1, &afont8x6, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 12, line2, &afont8x6, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 24, line3, &afont8x6, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 36, line4, &afont8x6, OLED_COLOR_NORMAL);

    // 在右上角显示模式指示
    if (display_mode == DISPLAY_MODE_DHT11) {
        OLED_PrintASCIIString(100, 0, "T&H", &afont8x6, OLED_COLOR_NORMAL);
    } else {
        OLED_PrintASCIIString(100, 0, "GAS", &afont8x6, OLED_COLOR_NORMAL);
    }

    OLED_ShowFrame();
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_TIM2_Init();
  MX_I2C3_Init();
  MX_USART3_UART_Init();
  MX_TIM6_Init();
  MX_ADC1_Init();
  MX_TIM7_Init();
  MX_UART4_Init();
  /* USER CODE BEGIN 2 */
  HAL_Delay(20); // 单片机启动比OLED上电快,需要延迟等待一下
  OLED_Init();

  FAN1_Control_Close();
  FAN2_Control_Close();


  Warning_Control_Close();

  // DHT11初始化
  DHT11_Init();

  // DTU初始化
  DTU_Init();

  // MQ135初始化
  MQ135_Init();

  printf("STM32G474 Multi-Sensor Environmental Monitor\r\n");
  printf("=============================================\r\n");
  printf("传感器: DHT11(温湿度) + MQ135(气体)\r\n");
  printf("=============================================\r\n");


  //云台初始化
  Cloud_Console_Init();

  // 初始启动DMA接收（使用缓冲区1）
  HAL_UARTEx_ReceiveToIdle_DMA(&huart1, RxBuffer_mn1, sizeof(RxBuffer_mn1));
  __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);

  // 启动界面（使用现有字体和图片）
  OLED_NewFrame();
  OLED_DrawImage((128 - (iotImg.w)) / 2, 0, &iotImg, OLED_COLOR_NORMAL);
  OLED_PrintString(0, 64 - 16, "猪圈模型", &font16x16, OLED_COLOR_NORMAL);
  OLED_ShowFrame();
  HAL_Delay(1000);

  // 启动传感器定时器系统
  Setup_Sensor_Timer_System();
  // 传感器预热提示
  OLED_NewFrame();
  OLED_PrintASCIIString(0, 0, "Multi-Sensor", &afont12x6, OLED_COLOR_NORMAL);
  OLED_PrintASCIIString(0, 16, "Warming Up...", &afont12x6, OLED_COLOR_NORMAL);
  OLED_PrintASCIIString(0, 32, "Please Wait", &afont12x6, OLED_COLOR_NORMAL);
  OLED_ShowFrame();

  // 检查传感器预热状态
  while(!MQ135_IsWarmedUp()) {
      OLED_NewFrame();
      OLED_PrintASCIIString(0, 0, "MQ135 Warming", &afont12x6, OLED_COLOR_NORMAL);
      OLED_PrintASCIIString(0, 16, "Please Wait...", &afont12x6, OLED_COLOR_NORMAL);

      uint32_t elapsed = HAL_GetTick() / 1000;
      uint32_t remaining = (30 > elapsed) ? (30 - elapsed) : 0;
      char countdown[32];
      sprintf(countdown, "Time: %lus", remaining);
      OLED_PrintASCIIString(0, 32, countdown, &afont12x6, OLED_COLOR_NORMAL);

      // 进度条显示
      uint8_t progress = (elapsed * 100) / 30;
      if (progress > 100) progress = 100;
      OLED_DrawRectangle(10, 50, 108, 10, OLED_COLOR_NORMAL);
      OLED_DrawFilledRectangle(12, 52, (progress * 104) / 100, 6, OLED_COLOR_NORMAL);

      OLED_ShowFrame();
      HAL_Delay(1000);
  }

  printf("所有传感器预热完成，开始正常工作\r\n");



  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint32_t last_status_print = 0;
  while (1)
  {
      // 每10秒打印一次系统状态
      if (HAL_GetTick() - last_status_print > 10000) {
          SensorTaskState_t current_state = Sensor_Task_GetState();
          SensorData_t* data = Sensor_Task_GetData();
          printf("=== 系统状态: 任务状态=%d, 读取次数=%lu, 错误次数=%lu, DTU忙=%d ===\r\n",
                 current_state, data->read_count, data->error_count, DTU_Is_Busy());
          last_status_print = HAL_GetTick();
      }

      // 检查是否有新的传感器数据
	  if (Sensor_Task_IsDataReady()) {
	      SensorData_t* data = Sensor_Task_GetData();

	      // 风扇控制逻辑 - 满足任一条件就开启风扇
	      if (data->temperature > 30.0f ||
	          data->humidity > 60.0f ||
	          data->gas_data.co2_ppm > 1000.0f ||
	          data->gas_data.nh3_ppm > 8.0f) {

	          FAN1_Control_Open();
	          Warning_Control_Open();
	      } else {
	          FAN1_Control_Close();
	          Warning_Control_Close();
	      }

	      // 清除数据就绪标志
	      Sensor_Task_ClearDataReady();
	  }

      // 云台控制逻辑
       if (angle_calculation_requested) {
          Calculate_Angle_Init();
      }
      Cloud_Console_Update_Angle();

      // 水泵控制
      if (PUMP_requested == 1 && Cloud_Console_gimbal.is_moving == 0) {
          Pump_Control_Open();
      } else if (PUMP_requested == 0) {
          Pump_Control_Close();
      }

      // 预警控制
      if (Warning_Mark == 1) {
          Warning_Control_Open();
      } else {
          Warning_Control_Close();
      }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
