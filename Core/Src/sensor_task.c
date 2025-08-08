#include "sensor_task.h"
#include "oled.h"
#include "font.h"
#include <stdio.h>
#include <string.h>

// 静态变量
static SensorTaskState_t task_state = SENSOR_TASK_IDLE;
static SensorData_t sensor_data = {0};
static uint32_t task_start_time = 0;
static uint32_t send_timeout = 3000; // 3秒发送超时
static uint32_t global_task_timeout = 15000; // 15秒全局任务超时
static uint8_t task_enabled = 0;

// 显示相关变量
static uint8_t display_mode = 0; // 0: DHT11, 1: MQ135
static uint32_t last_display_switch = 0;
static const uint32_t DISPLAY_SWITCH_TIME = 2000; // 2秒切换

/**
 * @brief 初始化传感器任务
 */
void Sensor_Task_Init(void)
{
    // 初始化传感器数据
    memset(&sensor_data, 0, sizeof(sensor_data));

    task_state = SENSOR_TASK_IDLE;
    task_enabled = 0;

    printf("传感器任务模块初始化完成\r\n");
}

/**
 * @brief 启动传感器任务
 */
void Sensor_Task_Start(void)
{
    task_enabled = 1;
    task_state = SENSOR_TASK_IDLE;
    printf("传感器任务已启动\r\n");
}

/**
 * @brief 停止传感器任务
 */
void Sensor_Task_Stop(void)
{
    task_enabled = 0;
    task_state = SENSOR_TASK_IDLE;
    printf("传感器任务已停止\r\n");
}

/**
 * @brief 获取传感器数据指针
 */
SensorData_t* Sensor_Task_GetData(void)
{
    return &sensor_data;
}

/**
 * @brief 检查数据是否就绪
 */
uint8_t Sensor_Task_IsDataReady(void)
{
    return sensor_data.data_ready;
}

/**
 * @brief 清除数据就绪标志
 */
void Sensor_Task_ClearDataReady(void)
{
    sensor_data.data_ready = 0;
}

/**
 * @brief 获取当前传感器任务状态
 */
SensorTaskState_t Sensor_Task_GetState(void)
{
    return task_state;
}

/**
 * @brief 显示传感器数据到OLED
 */
static void Display_Sensor_Data_Internal(void)
{
    char line1[32], line2[32], line3[32], line4[32];

    // 检查是否需要切换显示模式
    if (HAL_GetTick() - last_display_switch > DISPLAY_SWITCH_TIME) {
        display_mode = (display_mode == 0) ? 1 : 0;
        last_display_switch = HAL_GetTick();
    }

    OLED_NewFrame();

    if (display_mode == 0) {
        // 显示温湿度数据
        sprintf(line1, "=== DHT11 ===");
        sprintf(line2, "T:%.1fC", sensor_data.temperature);
        sprintf(line3, "H:%.1f%%", sensor_data.humidity);
        sprintf(line4, "Air:%s", MQ135_GetQualityString(sensor_data.gas_data.air_quality));
    } else {
        // 显示气体数据
        sprintf(line1, "=== MQ135 ===");
        sprintf(line2, "CO2:%.0fppm", sensor_data.gas_data.co2_ppm);
        sprintf(line3, "NH3:%.1fppm", sensor_data.gas_data.nh3_ppm);
        sprintf(line4, "Q:%d %s", sensor_data.gas_data.air_quality,
                MQ135_GetQualityString(sensor_data.gas_data.air_quality));
    }

    // 显示文本
    OLED_PrintASCIIString(0, 0, line1, &afont8x6, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 12, line2, &afont8x6, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 24, line3, &afont8x6, OLED_COLOR_NORMAL);
    OLED_PrintASCIIString(0, 36, line4, &afont8x6, OLED_COLOR_NORMAL);

    // 状态指示
    sprintf(line1, "Cnt:%lu", sensor_data.read_count);
    OLED_PrintASCIIString(0, 48, line1, &afont8x6, OLED_COLOR_NORMAL);

    // 模式指示
    if (display_mode == 0) {
        OLED_PrintASCIIString(100, 0, "T&H", &afont8x6, OLED_COLOR_NORMAL);
    } else {
        OLED_PrintASCIIString(100, 0, "GAS", &afont8x6, OLED_COLOR_NORMAL);
    }

    OLED_ShowFrame();
}

/**
 * @brief 发送综合传感器数据到DTU
 */
static uint8_t Send_Comprehensive_Data(void)
{
    char comprehensive_json[250];

    int len = sprintf(comprehensive_json,
            "attributes,{\"temperature\":%.1f,\"humidity\":%.1f,"
            "\"co2\":%.0f,\"nh3\":%.1f,\"alcohol\":%.1f,"
            "\"air_quality\":%d,\"quality_desc\":\"%s\","
            "\"read_count\":%lu,\"error_count\":%lu,"
            "\"timestamp\":%lu}",
            sensor_data.temperature, sensor_data.humidity,
            sensor_data.gas_data.co2_ppm, sensor_data.gas_data.nh3_ppm,
            sensor_data.gas_data.alcohol_ppm,
            sensor_data.gas_data.air_quality,
            MQ135_GetQualityString(sensor_data.gas_data.air_quality),
            sensor_data.read_count, sensor_data.error_count,
            HAL_GetTick());

    return DTU_Send_Custom_JSON(comprehensive_json);
}

/**
 * @brief 传感器任务处理函数（在定时器中断中调用）
 */
void Sensor_Task_Handler(void)
{
    if (!task_enabled) {
        return;
    }

    // 全局超时检查 - 防止任务卡死
    if (task_state != SENSOR_TASK_IDLE && 
        (HAL_GetTick() - task_start_time) > global_task_timeout) {
        printf("传感器任务全局超时，强制重置到空闲状态\r\n");
        sensor_data.error_count++;
        task_state = SENSOR_TASK_IDLE;
        return;
    }

    switch (task_state) {
        case SENSOR_TASK_IDLE:
            // 开始新的读取周期
            sensor_data.read_count++;
            task_state = SENSOR_TASK_READING_DHT11;
            task_start_time = HAL_GetTick();
            printf("\r\n=== 传感器读取周期开始 [%lu] ===\r\n", sensor_data.read_count);
            break;

        case SENSOR_TASK_READING_DHT11:
            // 读取DHT11数据
            sensor_data.dht11_status = DHT11_GetTemperatureHumidity(
                &sensor_data.temperature, &sensor_data.humidity);

            if (sensor_data.dht11_status == DHT11_OK) {
                printf("DHT11读取成功: T=%.1f°C, H=%.1f%%\r\n",
                       sensor_data.temperature, sensor_data.humidity);
                task_state = SENSOR_TASK_READING_MQ135;
            } else {
                printf("DHT11读取失败: 状态=%d\r\n", sensor_data.dht11_status);
                sensor_data.error_count++;
                task_state = SENSOR_TASK_ERROR;
            }
            break;

        case SENSOR_TASK_READING_MQ135:
            // 读取MQ135数据
            sensor_data.mq135_status = MQ135_ReadData(&sensor_data.gas_data);

            if (sensor_data.mq135_status == 0) {
                printf("MQ135读取成功: CO2=%.0fppm, NH3=%.1fppm, 质量=%d\r\n",
                       sensor_data.gas_data.co2_ppm, sensor_data.gas_data.nh3_ppm,
                       sensor_data.gas_data.air_quality);
                task_state = SENSOR_TASK_SENDING_DATA;
            } else {
                printf("MQ135读取失败: 状态=%d\r\n", sensor_data.mq135_status);
                sensor_data.error_count++;
                task_state = SENSOR_TASK_ERROR;
            }
            break;

        case SENSOR_TASK_SENDING_DATA:
            // 发送数据到DTU
            if (DTU_Is_Busy()) {
                // DTU忙碌，等待
                printf("DTU忙碌中，等待完成...\r\n");
                if (HAL_GetTick() - task_start_time > send_timeout) {
                    printf("DTU发送超时，错误恢复\r\n");
                    task_state = SENSOR_TASK_ERROR;
                }
                return; // 继续等待
            }

            printf("开始发送传感器数据到DTU...\r\n");
            uint8_t send_result = Send_Comprehensive_Data();
            if (send_result == 0) {
                printf("数据发送启动成功，等待完成\r\n");
                task_state = SENSOR_TASK_WAITING_SEND_COMPLETE;
                task_start_time = HAL_GetTick(); // 重置超时计时
            } else {
                printf("数据发送启动失败: %d\r\n", send_result);
                sensor_data.error_count++;
                task_state = SENSOR_TASK_ERROR;
            }
            break;

        case SENSOR_TASK_WAITING_SEND_COMPLETE:
            // 等待DTU发送完成
            if (!DTU_Is_Busy()) {
                // 发送完成
                printf("数据发送完成，读取周期 [%lu] 结束\r\n", sensor_data.read_count);
                sensor_data.data_ready = 1; // 标记数据就绪

                // 更新OLED显示
                Display_Sensor_Data_Internal();

                task_state = SENSOR_TASK_IDLE; // 回到空闲状态，等待下次定时器触发
            } else if (HAL_GetTick() - task_start_time > send_timeout) {
                printf("DTU发送完成等待超时，任务恢复\r\n");
                sensor_data.error_count++;
                task_state = SENSOR_TASK_ERROR;
            }
            break;

        case SENSOR_TASK_ERROR:
            // 错误处理
            printf("传感器任务出现错误，重置到空闲状态\r\n");
            task_state = SENSOR_TASK_IDLE;

            // 发送错误信息
            char error_json[100];
            sprintf(error_json,
                    "attributes,{\"error\":true,\"dht_status\":%d,\"gas_status\":%d,\"error_count\":%lu}",
                    sensor_data.dht11_status, sensor_data.mq135_status, sensor_data.error_count);
            DTU_Send_Custom_JSON(error_json);
            break;

        default:
            task_state = SENSOR_TASK_IDLE;
            break;
    }
}
