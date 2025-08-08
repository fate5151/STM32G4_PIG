#include "dtu.h"
#include <string.h>
#include <stdio.h>

#define DTU_RX_BUF_SIZE 128
uint8_t dtu_rx_buf[DTU_RX_BUF_SIZE];

// DMA发送相关变量 - 统一管理
static char dtu_send_buffer[256];  // 统一发送缓冲区（增大容量）
static volatile uint8_t dtu_tx_busy = 0;  // 统一发送忙标志

/**
 * @brief 初始化 DTU 接收功能（使用 DMA + Idle 中断）
 */
void DTU_Init(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, dtu_rx_buf, DTU_RX_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);  // 禁用半满中断

    // 初始化发送状态
    dtu_tx_busy = 0;

    printf("DTU模块初始化完成\r\n");
}

/**
 * @brief 向 DTU 发送 JSON 格式的温湿度数据
 * @param temperature 温度值
 * @param humidity 湿度值
 * @return 0: 成功启动发送, 1: 发送失败
 */
uint8_t DTU_Send_JSON(int temperature, int humidity)
{
    char json_data[100];
    int len = snprintf(json_data, sizeof(json_data),
                      "attributes,{\"temperature\":%d,\"humidity\":%d}",
                      temperature, humidity);

    if (len <= 0 || len >= sizeof(json_data)) {
        printf("DTU JSON格式化失败\r\n");
        return 1;
    }

    return DTU_Send_Custom_Data((uint8_t*)json_data, len);
}

/**
 * @brief 发送自定义JSON字符串
 * @param json_str JSON字符串
 * @return 0: 成功启动发送, 1: 发送失败
 */
uint8_t DTU_Send_Custom_JSON(const char* json_str)
{
    if (json_str == NULL) {
        return 1;
    }

    return DTU_Send_Custom_Data((uint8_t*)json_str, strlen(json_str));
}

/**
 * @brief 发送自定义数据（统一DMA发送接口）
 * @param data 数据指针
 * @param length 数据长度
 * @return 0: 成功启动发送, 1: 发送失败
 */
uint8_t DTU_Send_Custom_Data(const uint8_t* data, uint16_t length)
{
    if (data == NULL || length == 0) {
        printf("DTU发送参数无效\r\n");
        return 1;
    }

    // 检查是否正在发送
    if (dtu_tx_busy) {
        printf("DTU正忙，跳过发送\r\n");
        return 1;  // 发送忙碌
    }

    // 检查数据长度
    if (length >= sizeof(dtu_send_buffer)) {
        printf("DTU数据太长: %d > %d\r\n", length, sizeof(dtu_send_buffer)-1);
        return 1;
    }

    // 复制数据到发送缓冲区
    memcpy(dtu_send_buffer, data, length);
    dtu_send_buffer[length] = '\0';  // 添加结束符

    // 设置忙标志
    dtu_tx_busy = 1;

    // 使用DMA发送
    HAL_StatusTypeDef status = HAL_UART_Transmit_DMA(&huart3, (uint8_t *)dtu_send_buffer, length);

    if (status != HAL_OK) {
        dtu_tx_busy = 0;  // 发送失败，清除忙标志
        printf("DTU DMA发送启动失败: %d\r\n", status);
        return 1;
    }

    printf("DTU发送数据[%d字节]: %s\r\n", length, dtu_send_buffer);
    return 0;  // 成功启动发送
}

/**
 * @brief DTU 串口接收空闲回调
 */
void HAL_UARTEx_RxEventCallback_dtu(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart == &huart3) {
        // 重新启动接收
        HAL_UARTEx_ReceiveToIdle_DMA(&huart3, dtu_rx_buf, DTU_RX_BUF_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart3_rx, DMA_IT_HT);
    }
}

/**
 * @brief DTU DMA发送完成回调
 */
void HAL_UART_TxCpltCallback_DTU(UART_HandleTypeDef *huart)
{
    if (huart == &huart3) {
        dtu_tx_busy = 0;  // 清除忙标志
        printf("DTU数据发送完成，忙标志已清除\r\n");
    }
}

/**
 * @brief 检查DTU是否正在发送
 */
uint8_t DTU_Is_Busy(void)
{
    return dtu_tx_busy;
}

/**
 * @brief 等待DTU发送完成
 */
uint8_t DTU_Wait_Send_Complete(uint32_t timeout_ms)
{
    uint32_t start_time = HAL_GetTick();

    while (dtu_tx_busy) {
        if (HAL_GetTick() - start_time > timeout_ms) {
            printf("DTU发送等待超时\r\n");
            return 1;  // 超时
        }
        HAL_Delay(10);
    }

    return 0;  // 发送完成
}
