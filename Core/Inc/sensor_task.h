#ifndef __SENSOR_TASK_H
#define __SENSOR_TASK_H

#include "main.h"
#include "dht11.h"
#include "mq135.h"
#include "dtu.h"

// 传感器任务状态
typedef enum {
    SENSOR_TASK_IDLE = 0,
    SENSOR_TASK_READING_DHT11,
    SENSOR_TASK_READING_MQ135,
    SENSOR_TASK_SENDING_DATA,
    SENSOR_TASK_WAITING_SEND_COMPLETE,
    SENSOR_TASK_ERROR
} SensorTaskState_t;

// 传感器数据结构
typedef struct {
    float temperature;
    float humidity;
    MQ135_Data gas_data;
    uint8_t dht11_status;
    uint8_t mq135_status;
    uint32_t read_count;
    uint32_t error_count;
    uint8_t data_ready;
} SensorData_t;

// 函数声明
void Sensor_Task_Init(void);
void Sensor_Task_Start(void);
void Sensor_Task_Stop(void);
void Sensor_Task_Handler(void);
SensorData_t* Sensor_Task_GetData(void);
uint8_t Sensor_Task_IsDataReady(void);
void Sensor_Task_ClearDataReady(void);
SensorTaskState_t Sensor_Task_GetState(void);  // 获取当前任务状态

#endif
