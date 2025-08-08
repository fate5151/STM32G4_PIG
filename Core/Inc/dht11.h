/* dht11.h */
#ifndef __DHT11_H__
#define __DHT11_H__

#include "main.h"
#include "gpio.h"

// DHT11 connected GPIO pin definition
#define DHT11_PORT      GPIOA
#define DHT11_PIN       GPIO_PIN_10

// DHT11 status codes
#define DHT11_OK                0   // Success
#define DHT11_ERROR_NO_RESPONSE 1   // No response from sensor
#define DHT11_ERROR_CHECKSUM    2   // Checksum error
#define DHT11_ERROR_DATA_READ   3   // Error during data reading

// DHT11 data structure
typedef struct {
    uint8_t humidity_int;     // Humidity integer part
    uint8_t humidity_dec;     // Humidity decimal part
    uint8_t temperature_int;  // Temperature integer part
    uint8_t temperature_dec;  // Temperature decimal part
    uint8_t checksum;         // Checksum
} DHT11_Data;

// Function declarations
void DHT11_Init(void);
uint8_t DHT11_ReadData(DHT11_Data *data);
uint8_t DHT11_GetTemperatureHumidity(float *temperature, float *humidity);

#endif /* __DHT11_H__ */
