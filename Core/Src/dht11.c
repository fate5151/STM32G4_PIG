/* dht11.c - 使用定时器延时版本 */

#include "dht11.h"
#include "tim.h"

// 私有函数声明
static void DHT11_SetOutput(void);
static void DHT11_SetInput(void);
static void DHT11_Start(void);
static uint8_t DHT11_CheckResponse(void);
static uint8_t DHT11_ReadByte(void);

//// 针对170MHz优化的微秒延时函数
//static void delay_us(uint32_t us)
//{
//    // 170MHz系统时钟的精确延时
//    // 考虑到指令执行开销，使用更精确的系数
//    uint32_t delay = us * (SystemCoreClock / 1000000) / 5;
//    while(delay--);
//}

// 设置DHT11引脚为输出模式
static void DHT11_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

// 设置DHT11引脚为输入模式（带内部上拉）
static void DHT11_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

// 发送启动信号 - 170MHz优化
static void DHT11_Start(void)
{
    DHT11_SetOutput();

    // 确保初始状态为高
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    delay_us_timer(100);  // 增加初始延时

    // 拉低至少18ms，使用20ms保险
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    delay_ms_timer(20);

    // 拉高20-40us，在170MHz下需要更精确
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    delay_us_timer(30);

    // 切换为输入模式
    DHT11_SetInput();
}

// 检查DHT11响应 - 170MHz优化
static uint8_t DHT11_CheckResponse(void)
{
    uint32_t timeout;

    // 等待DHT11拉低（80us响应信号开始）
    timeout = 500;  // 在170MHz下增加超时计数
    while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET && timeout > 0)
    {
    	delay_us_timer(1);
        timeout--;
    }
    if(timeout == 0) return 0;

    // 等待DHT11拉高（80us响应信号）
    timeout = 500;
    while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_RESET && timeout > 0)
    {
    	delay_us_timer(1);
        timeout--;
    }
    if(timeout == 0) return 0;

    // 等待DHT11拉低（准备发送数据）
    timeout = 500;
    while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET && timeout > 0)
    {
    	delay_us_timer(1);
        timeout--;
    }
    if(timeout == 0) return 0;

    return 1;
}

// 读取一个字节数据 - 170MHz关键优化
static uint8_t DHT11_ReadByte(void)
{
    uint8_t data = 0;
    uint32_t timeout;

    for(int i = 0; i < 8; i++)
    {
        // 等待数据位开始（低电平结束）
        timeout = 300;  // 170MHz下增加超时
        while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_RESET && timeout > 0)
        {
        	delay_us_timer(1);
            timeout--;
        }
        if(timeout == 0) return 0xFF;

        // 关键时序点：在170MHz下需要更精确的时间判断
        // DHT11时序：0 = 26-28us高电平，1 = 70us高电平
        // 我们在40us时检测，这样可以区分0和1
        delay_us_timer(40);

        // 检测当前电平状态
        if(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET)
        {
            data |= (1 << (7 - i));  // 仍为高电平 = 1

            // 等待高电平结束
            timeout = 300;
            while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET && timeout > 0)
            {
            	delay_us_timer(1);
                timeout--;
            }
            if(timeout == 0) return 0xFF;
        }
        // 如果是低电平，数据位就是0
    }

    return data;
}

// 读取DHT11数据
uint8_t DHT11_ReadData(DHT11_Data *data)
{
    uint8_t bytes[5] = {0};

    // 发送启动信号
    DHT11_Start();

    // 检查响应
    if(!DHT11_CheckResponse())
    {
        return DHT11_ERROR_NO_RESPONSE;
    }

    // 读取5个字节数据
    for(int i = 0; i < 5; i++)
    {
        bytes[i] = DHT11_ReadByte();
        if(bytes[i] == 0xFF)
        {
            return DHT11_ERROR_DATA_READ;
        }
    }

    // 校验数据
    uint8_t checksum = bytes[0] + bytes[1] + bytes[2] + bytes[3];
    if(checksum != bytes[4])
    {
        return DHT11_ERROR_CHECKSUM;
    }

    // 保存数据
    data->humidity_int = bytes[0];
    data->humidity_dec = bytes[1];
    data->temperature_int = bytes[2];
    data->temperature_dec = bytes[3];
    data->checksum = bytes[4];

    return DHT11_OK;
}

// DHT11初始化
void DHT11_Init(void)
{
    // 设置为输入模式，内部上拉
    DHT11_SetInput();

    // DHT11需要足够的启动时间
    delay_ms_timer(2000);
}

// 获取温湿度值
uint8_t DHT11_GetTemperatureHumidity(float *temperature, float *humidity)
{
    DHT11_Data data;
    uint8_t status = DHT11_ReadData(&data);

    if(status == DHT11_OK)
    {
        *humidity = data.humidity_int + data.humidity_dec * 0.1f;
        *temperature = data.temperature_int + data.temperature_dec * 0.1f;
        return DHT11_OK;
    }

    return status;
}
