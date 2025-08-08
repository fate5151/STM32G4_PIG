#ifndef CLPL_USART_H
#define CLPL_USART_H

#include "main.h"
#include "usart.h"
#include <string.h>

/* 缓冲区大小定义 */
#ifndef RXBUFFER_MAXSIZE
#define RXBUFFER_MAXSIZE 128
#endif
#define DTU_RXBUFFER_MAXSIZE 128
#define TXBUFFER_MAXSIZE 128
#define TARGET_SIZE 32

/* 数据包相关定义 */
#define PACKET_HEADER_SIZE 2
#define PACKET_TRAILER_SIZE 2

/* 外部变量声明 */
extern uint8_t RxBuffer_mn1[RXBUFFER_MAXSIZE];
extern uint8_t RxBuffer_mn2[RXBUFFER_MAXSIZE];
extern uint8_t Target[TARGET_SIZE];
extern uint16_t TargetLength;
extern uint8_t* activeRxBuffer;
extern volatile uint8_t* readyToSendBuffer;
extern volatile uint16_t sendSize;
extern uint8_t RxBuffer_dtu[DTU_RXBUFFER_MAXSIZE];
extern volatile uint16_t dtuDataSize;
extern uint8_t RxBuffer_usart2[64];

/* 数据包头尾声明 */
extern const uint8_t PACKET_HEADER[PACKET_HEADER_SIZE];
extern const uint8_t PACKET_TRAILER[PACKET_TRAILER_SIZE];

/* 外部变量声明（Point结构体在main.h中定义） */
extern Point PointA, PointB;
extern uint8_t Homing_Mark;
extern uint8_t angle_calculation_requested;
extern uint8_t PUMP_requested;

/* 函数声明 */

/**
 * @brief 预处理接收到的数据
 * @param source 源数据指针
 * @param length 数据长度
 * @return 1: 成功, 0: 失败
 */
uint8_t Pretreat_Target(volatile uint8_t* source, uint16_t length);

/**
 * @brief 串口接收空闲回调函数
 * @param huart 串口句柄
 * @param Size 接收数据大小
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size);

/**
 * @brief 串口错误回调函数
 * @param huart 串口句柄
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);

/**
 * @brief 通过串口3发送 DTU 数据（使用DMA）
 * @param pData 发送数据指针
 * @param len 发送数据长度
 * @return 0: 成功启动发送, 1: 发送忙碌或参数错误
 */
uint8_t DTU_Send_DMA(uint8_t *pData, uint16_t len);

/**
 * @brief 通过串口3发送 DTU 数据（阻塞方式，兼容旧版本）
 * @param pData 发送数据指针
 * @param len 发送数据长度
 */
void DTU_Send(uint8_t *pData, uint16_t len);

#endif /* CLPL_USART_H */
