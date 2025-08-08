#ifndef DTU_H
#define DTU_H

#include "main.h"
#include "usart.h"

/* 函数声明 */
uint8_t DTU_Send_Custom_Data(const uint8_t* data, uint16_t length);
uint8_t DTU_Send_Custom_JSON(const char* json_str);
/**
 * @brief 初始化 DTU 接收功能
 */
void DTU_Init(void);

/**
 * @brief 向 DTU 发送 JSON 格式的数据（使用DMA）
 * @param temperature 温度值
 * @param humidity 湿度值
 * @return 0: 成功启动发送, 1: 发送忙碌
 */
uint8_t DTU_Send_JSON(int temperature, int humidity);

/**
 * @brief DTU 串口接收空闲回调
 * @param huart 串口句柄
 * @param Size 接收数据大小
 */
void HAL_UARTEx_RxEventCallback_dtu(UART_HandleTypeDef *huart, uint16_t Size);

/**
 * @brief DTU DMA发送完成回调
 * @param huart 串口句柄
 */
void HAL_UART_TxCpltCallback_DTU(UART_HandleTypeDef *huart);

/**
 * @brief 检查DTU是否正在发送
 * @return 0: 空闲, 1: 忙碌
 */
uint8_t DTU_Is_Busy(void);

/**
 * @brief 等待DTU发送完成
 * @param timeout_ms 超时时间（毫秒）
 * @return 0: 发送完成, 1: 超时
 */
uint8_t DTU_Wait_Send_Complete(uint32_t timeout_ms);

#endif /* DTU_H */
