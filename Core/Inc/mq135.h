#ifndef MQ135_H
#define MQ135_H

#include "main.h"
#include "adc.h"

/* MQ135配置参数 */
#define MQ135_ADC_CHANNEL       ADC_CHANNEL_1    // 使用ADC1通道1 (PA0)
#define MQ135_ADC_HANDLE        &hadc1           // ADC句柄
#define MQ135_VCC               3.3f             // 供电电压 (V)
#define MQ135_ADC_RESOLUTION    4096             // 12位ADC分辨率
#define MQ135_SAMPLE_COUNT      10               // 采样次数用于滤波

/* MQ135标定参数 */
#define MQ135_RO_CLEAN_AIR      10.0f            // 清洁空气中的电阻值(kΩ)
#define MQ135_RL_VALUE          10.0f            // 负载电阻值(kΩ)

/* 气体浓度计算参数 (根据数据手册调整) */
#define MQ135_CO2_A             116.6020682f     // CO2曲线参数A
#define MQ135_CO2_B             -2.769034857f    // CO2曲线参数B
#define MQ135_NH3_A             102.2f           // NH3曲线参数A
#define MQ135_NH3_B             -2.473f          // NH3曲线参数B
#define MQ135_ALCOHOL_A         77.255f          // 酒精曲线参数A
#define MQ135_ALCOHOL_B         -3.18f           // 酒精曲线参数B

/* 数据结构 */
typedef struct {
    uint16_t adc_raw;           // ADC原始值
    float voltage;              // 电压值 (V)
    float resistance;           // 传感器电阻值 (kΩ)
    float rs_ro_ratio;          // Rs/Ro比值
    float co2_ppm;              // CO2浓度 (ppm)
    float nh3_ppm;              // NH3浓度 (ppm)
    float alcohol_ppm;          // 酒精浓度 (ppm)
    uint8_t air_quality;        // 空气质量等级 (0-5: 优秀-危险)
} MQ135_Data;

/* 函数声明 */

/**
 * @brief MQ135传感器初始化
 */
void MQ135_Init(void);

/**
 * @brief 读取MQ135 ADC原始值
 * @return ADC原始值
 */
uint16_t MQ135_ReadADC(void);

/**
 * @brief 读取MQ135传感器数据
 * @param data 传感器数据结构指针
 * @return 0: 成功, 1: 失败
 */
uint8_t MQ135_ReadData(MQ135_Data *data);

/**
 * @brief 计算传感器电阻值
 * @param adc_value ADC值
 * @return 传感器电阻值 (kΩ)
 */
float MQ135_CalculateResistance(uint16_t adc_value);

/**
 * @brief 计算CO2浓度
 * @param rs_ro_ratio Rs/Ro比值
 * @return CO2浓度 (ppm)
 */
float MQ135_CalculateCO2(float rs_ro_ratio);

/**
 * @brief 计算NH3浓度
 * @param rs_ro_ratio Rs/Ro比值
 * @return NH3浓度 (ppm)
 */
float MQ135_CalculateNH3(float rs_ro_ratio);

/**
 * @brief 计算酒精浓度
 * @param rs_ro_ratio Rs/Ro比值
 * @return 酒精浓度 (ppm)
 */
float MQ135_CalculateAlcohol(float rs_ro_ratio);

/**
 * @brief 评估空气质量等级
 * @param data 传感器数据
 * @return 空气质量等级 (0-5)
 */
uint8_t MQ135_GetAirQuality(MQ135_Data *data);

/**
 * @brief 传感器预热检查
 * @return 0: 预热完成, 1: 预热中
 */
uint8_t MQ135_IsWarmedUp(void);

/**
 * @brief 获取空气质量描述
 * @param quality 空气质量等级
 * @return 质量描述字符串
 */
const char* MQ135_GetQualityString(uint8_t quality);

#endif /* MQ135_H */
