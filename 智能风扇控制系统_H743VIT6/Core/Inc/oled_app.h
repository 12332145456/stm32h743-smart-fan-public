#ifndef OLED_APP_H
#define OLED_APP_H

#include "stm32h7xx_hal.h"

extern volatile HAL_StatusTypeDef OLED_App_LastStatus;
extern volatile uint8_t OLED_App_Stage;

HAL_StatusTypeDef OLED_App_Init(I2C_HandleTypeDef *hi2c);
void OLED_App_Task(void);
HAL_StatusTypeDef OLED_App_Clear(void);
HAL_StatusTypeDef OLED_App_ShowChar(uint8_t line, uint8_t column, char character);
HAL_StatusTypeDef OLED_App_ShowString(uint8_t line, uint8_t column, const char *string);
HAL_StatusTypeDef OLED_App_ShowNum(uint8_t line, uint8_t column,
                                   uint32_t number, uint8_t length);
HAL_StatusTypeDef OLED_App_ShowSignedNum(uint8_t line, uint8_t column,
                                         int32_t number, uint8_t length);
HAL_StatusTypeDef OLED_App_ShowHexNum(uint8_t line, uint8_t column,
                                      uint32_t number, uint8_t length);
HAL_StatusTypeDef OLED_App_ShowBinNum(uint8_t line, uint8_t column,
                                      uint32_t number, uint8_t length);

#endif /* OLED_APP_H */
