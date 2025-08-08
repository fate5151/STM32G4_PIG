#include "mq135.h"
#include <math.h>
#include "tim.h"
#include <string.h>
#include <stdio.h>

// 静态变量
static uint32_t mq135_init_time = 0;    // 初始化时间戳
static float mq135_ro = MQ135_RO_CLEAN_AIR;  // 清洁空气中的电阻值

/**
 * @brief MQ135传感器初始化
 */
void MQ135_Init(void)
{
    // 启动ADC
    HAL_ADC_Start(MQ135_ADC_HANDLE);

    // 记录初始化时间，用于预热检查
    mq135_init_time = HAL_GetTick();

    printf("MQ135 传感器初始化完成，开始预热...\r\n");
    printf("注意：MQ135需要预热24小时才能获得准确数据\r\n");
}

/**
 * @brief 读取MQ135 ADC原始值（多次采样滤波）
 * @return ADC原始值
 */
uint16_t MQ135_ReadADC(void)
{
    uint32_t adc_sum = 0;
    uint16_t adc_value = 0;
    uint8_t valid_count = 0;

    // 多次采样取平均值，减少噪声
    for(int i = 0; i < MQ135_SAMPLE_COUNT; i++)
    {
        // 启动ADC转换
        HAL_ADC_Start(MQ135_ADC_HANDLE);

        // 等待转换完成
        if(HAL_ADC_PollForConversion(MQ135_ADC_HANDLE, 100) == HAL_OK)
        {
            adc_value = HAL_ADC_GetValue(MQ135_ADC_HANDLE);
            adc_sum += adc_value;
            valid_count++;

            // 调试输出每次采样值
            printf("ADC采样[%d]: %d\r\n", i, adc_value);
        }
        else
        {
            printf("ADC转换超时[%d]\r\n", i);
        }

        HAL_ADC_Stop(MQ135_ADC_HANDLE);
        delay_ms_timer(10);  // 采样间隔
    }

    if(valid_count > 0) {
        uint16_t avg_value = adc_sum / valid_count;
        printf("ADC平均值: %d (有效采样: %d/%d)\r\n", avg_value, valid_count, MQ135_SAMPLE_COUNT);
        return avg_value;
    } else {
        printf("ADC采样失败，返回0\r\n");
        return 0;
    }
}

/**
 * @brief 计算传感器电阻值
 * @param adc_value ADC值
 * @return 传感器电阻值 (kΩ)
 */
float MQ135_CalculateResistance(uint16_t adc_value)
{
    printf("\r\n=== 电阻计算过程 ===\r\n");
    printf("ADC原始值: %d\r\n", adc_value);

    if(adc_value == 0) {
        printf("ADC值为0，电阻计算失败\r\n");
        return 0.0f;
    }

    // 计算电压值
    float voltage = ((float)adc_value / MQ135_ADC_RESOLUTION) * MQ135_VCC;
    printf("计算电压: %.3fV (ADC: %d, 分辨率: %d, VCC: %.1fV)\r\n",
           voltage, adc_value, MQ135_ADC_RESOLUTION, MQ135_VCC);

    // 检查电压是否合理
    if(voltage >= MQ135_VCC) {
        printf("电压异常：%.3fV >= VCC(%.1fV)，电阻无穷大\r\n", voltage, MQ135_VCC);
        return 999999.0f;  // 返回一个很大的值表示异常
    }

    if(voltage <= 0.1f) {
        printf("电压过低：%.3fV，可能短路\r\n", voltage);
        return 0.0f;
    }

    // 计算传感器电阻 Rs = ((Vcc - V) / V) * RL
    float resistance = ((MQ135_VCC - voltage) / voltage) * MQ135_RL_VALUE;
    printf("电阻计算: Rs = ((%.1f - %.3f) / %.3f) * %.1f = %.2fkΩ\r\n",
           MQ135_VCC, voltage, voltage, MQ135_RL_VALUE, resistance);

    return resistance;
}

/**
 * @brief 计算CO2浓度（带调试信息）
 * @param rs_ro_ratio Rs/Ro比值
 * @return CO2浓度 (ppm)
 */
float MQ135_CalculateCO2(float rs_ro_ratio)
{
    printf("\r\n=== CO2浓度计算 ===\r\n");
    printf("Rs/Ro比值: %.3f\r\n", rs_ro_ratio);

    if(rs_ro_ratio <= 0) {
        printf("Rs/Ro比值异常(<= 0)，返回0\r\n");
        return 0.0f;
    }

    // CO2浓度 = A * (Rs/Ro)^B
    float power_result = powf(rs_ro_ratio, MQ135_CO2_B);
    float co2_ppm = MQ135_CO2_A * power_result;

    printf("计算过程: CO2 = %.1f * (%.3f)^(%.3f)\r\n",
           MQ135_CO2_A, rs_ro_ratio, MQ135_CO2_B);
    printf("        = %.1f * %.6f = %.1fppm\r\n",
           MQ135_CO2_A, power_result, co2_ppm);

    // 限制合理范围前先输出原始计算值
    printf("原始计算结果: %.1fppm\r\n", co2_ppm);

    // 限制合理范围
    if(co2_ppm < 300) {
        printf("CO2值过低，限制到300ppm\r\n");
        co2_ppm = 300;
    }
    if(co2_ppm > 5000) {
        printf("CO2值过高(%.1f)，限制到5000ppm\r\n", co2_ppm);
        co2_ppm = 5000;
    }

    printf("最终CO2浓度: %.1fppm\r\n", co2_ppm);
    return co2_ppm;
}

/**
 * @brief 计算NH3浓度
 * @param rs_ro_ratio Rs/Ro比值
 * @return NH3浓度 (ppm)
 */
float MQ135_CalculateNH3(float rs_ro_ratio)
{
    if(rs_ro_ratio <= 0) return 0.0f;

    // NH3浓度 = A * (Rs/Ro)^B
    float nh3_ppm = MQ135_NH3_A * powf(rs_ro_ratio, MQ135_NH3_B);

    // 限制合理范围
    if(nh3_ppm < 0) nh3_ppm = 0;
    if(nh3_ppm > 300) nh3_ppm = 300;

    return nh3_ppm;
}

/**
 * @brief 计算酒精浓度
 * @param rs_ro_ratio Rs/Ro比值
 * @return 酒精浓度 (ppm)
 */
float MQ135_CalculateAlcohol(float rs_ro_ratio)
{
    if(rs_ro_ratio <= 0) return 0.0f;

    // 酒精浓度 = A * (Rs/Ro)^B
    float alcohol_ppm = MQ135_ALCOHOL_A * powf(rs_ro_ratio, MQ135_ALCOHOL_B);

    // 限制合理范围
    if(alcohol_ppm < 0) alcohol_ppm = 0;
    if(alcohol_ppm > 1000) alcohol_ppm = 1000;

    return alcohol_ppm;
}

/**
 * @brief 评估空气质量等级
 * @param data 传感器数据
 * @return 空气质量等级 (0-5: 优秀-危险)
 */
uint8_t MQ135_GetAirQuality(MQ135_Data *data)
{
    // 综合评估CO2、NH3、酒精浓度
    uint8_t quality = 0;

    // CO2评估
    if(data->co2_ppm > 1000) quality += 1;      // 轻度污染
    if(data->co2_ppm > 2000) quality += 1;      // 中度污染
    if(data->co2_ppm > 3000) quality += 1;      // 重度污染

    // NH3评估
    if(data->nh3_ppm > 10) quality += 1;        // 有NH3污染
    if(data->nh3_ppm > 50) quality += 1;        // NH3严重污染

    // 酒精评估
    if(data->alcohol_ppm > 100) quality += 1;   // 有酒精气体

    // 限制范围0-5
    if(quality > 5) quality = 5;

    return quality;
}

/**
 * @brief 传感器预热检查
 * @return 0: 预热完成, 1: 预热中
 */
uint8_t MQ135_IsWarmedUp(void)
{
    // MQ135需要预热约24小时才能稳定，这里设置30秒用于测试
    uint32_t warm_up_time = 30000;  // 30秒 (实际应该是24小时)

    return (HAL_GetTick() - mq135_init_time) < warm_up_time ? 1 : 0;
}

/**
 * @brief 获取空气质量描述
 * @param quality 空气质量等级
 * @return 质量描述字符串
 */
const char* MQ135_GetQualityString(uint8_t quality)
{
    switch(quality)
    {
        case 0: return "Excellent";    // 优秀
        case 1: return "Good";         // 良好
        case 2: return "Moderate";     // 轻度污染
        case 3: return "Poor";         // 中度污染
        case 4: return "Unhealthy";    // 重度污染
        case 5: return "Dangerous";    // 危险
        default: return "Unknown";
    }
}

/**
 * @brief 读取MQ135传感器数据（调试版本）
 * @param data 传感器数据结构指针
 * @return 0: 成功, 1: 失败
 */
uint8_t MQ135_ReadData(MQ135_Data *data)
{
    if(data == NULL) return 1;

    printf("\r\n======== MQ135传感器数据读取开始 ========\r\n");

    // 清零数据结构
    memset(data, 0, sizeof(MQ135_Data));

    // 读取ADC原始值
    data->adc_raw = MQ135_ReadADC();

    // 计算电压
    data->voltage = ((float)data->adc_raw / MQ135_ADC_RESOLUTION) * MQ135_VCC;
    printf("计算电压: %.3fV\r\n", data->voltage);

    // 计算传感器电阻
    data->resistance = MQ135_CalculateResistance(data->adc_raw);
    printf("传感器电阻: %.2fkΩ\r\n", data->resistance);

    // 计算Rs/Ro比值
    if(mq135_ro > 0) {
        data->rs_ro_ratio = data->resistance / mq135_ro;
        printf("Rs/Ro比值: %.3f (Rs=%.2f, Ro=%.2f)\r\n",
               data->rs_ro_ratio, data->resistance, mq135_ro);
    } else {
        data->rs_ro_ratio = 1.0f;  // 默认值
        printf("Ro值异常，使用默认Rs/Ro=1.0\r\n");
    }

    // 计算各种气体浓度
    data->co2_ppm = MQ135_CalculateCO2(data->rs_ro_ratio);
    data->nh3_ppm = MQ135_CalculateNH3(data->rs_ro_ratio);
    data->alcohol_ppm = MQ135_CalculateAlcohol(data->rs_ro_ratio);

    // 评估空气质量
    data->air_quality = MQ135_GetAirQuality(data);

    printf("\r\n=== 最终结果 ===\r\n");
    printf("ADC原始值: %d\r\n", data->adc_raw);
    printf("电压: %.3fV\r\n", data->voltage);
    printf("电阻: %.2fkΩ\r\n", data->resistance);
    printf("Rs/Ro: %.3f\r\n", data->rs_ro_ratio);
    printf("CO2: %.1fppm\r\n", data->co2_ppm);
    printf("NH3: %.1fppm\r\n", data->nh3_ppm);
    printf("酒精: %.1fppm\r\n", data->alcohol_ppm);
    printf("空气质量: %d (%s)\r\n", data->air_quality, MQ135_GetQualityString(data->air_quality));
    printf("======== MQ135传感器数据读取结束 ========\r\n\r\n");

    return 0;
}

/**
 * @brief 简单的ADC测试函数
 * @return ADC原始值
 */
uint16_t MQ135_TestADC(void)
{
    printf("\r\n=== ADC测试 ===\r\n");

    HAL_ADC_Start(MQ135_ADC_HANDLE);

    if(HAL_ADC_PollForConversion(MQ135_ADC_HANDLE, 1000) == HAL_OK)
    {
        uint16_t adc_value = HAL_ADC_GetValue(MQ135_ADC_HANDLE);
        float voltage = (adc_value * 3.3f) / 4096.0f;

        printf("ADC原始值: %d\r\n", adc_value);
        printf("计算电压: %.3fV\r\n", voltage);
        printf("电压百分比: %.1f%%\r\n", (voltage / 3.3f) * 100);

        if(adc_value == 0) {
            printf("警告：ADC值为0，可能是接线问题\r\n");
        } else if(adc_value >= 4090) {
            printf("警告：ADC值接近满量程，可能是MQ135未连接\r\n");
        } else if(voltage < 0.5f) {
            printf("提示：电压较低，MQ135可能检测到高浓度气体\r\n");
        } else if(voltage > 2.8f) {
            printf("提示：电压较高，MQ135可能在清洁空气中\r\n");
        }

        HAL_ADC_Stop(MQ135_ADC_HANDLE);
        return adc_value;
    }
    else
    {
        printf("ADC转换失败\r\n");
        HAL_ADC_Stop(MQ135_ADC_HANDLE);
        return 0;
    }
}
