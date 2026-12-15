#ifndef __DS18B20_H
#define __DS18B20_H

#include "stm32f1xx_hal.h"


#define DS18B20_PORT    GPIOB
#define DS18B20_PIN     GPIO_PIN_12


#define DS18B20_IO_OUT() do { \
    GPIO_InitTypeDef GPIO_InitStruct = {0}; \
    GPIO_InitStruct.Pin = DS18B20_PIN; \
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; \
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; \
    HAL_GPIO_Init(DS18B20_PORT, &GPIO_InitStruct); \
    HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET);  \
} while(0)


#define DS18B20_IO_IN() do { \
    GPIO_InitTypeDef GPIO_InitStruct = {0}; \
    GPIO_InitStruct.Pin = DS18B20_PIN; \
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;  \
    GPIO_InitStruct.Pull = GPIO_PULLUP;     \
    HAL_GPIO_Init(DS18B20_PORT, &GPIO_InitStruct); \
} while(0)

// µçÆ½²Ù×÷£¨¼ò»¯£¬±ÜÃâºê¶¨ÒåÇ¶Ì×´íÎó£©
#define DS18B20_DQ_LOW()  HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET)
#define DS18B20_DQ_HIGH() HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET)
#define DS18B20_DQ_READ() HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN)


void DS18B20_Rst(void);
uint8_t DS18B20_Check(void);
uint8_t DS18B20_Read_Bit(void);
uint8_t DS18B20_Read_Byte(void);
void DS18B20_Write_Byte(uint8_t dat);
void DS18B20_Start(void);
uint8_t DS18B20_Init(void);
float DS18B20_GetTemF(void);

#endif /* __DS18B20_H */
