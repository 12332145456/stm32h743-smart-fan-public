#ifndef OLED_SSD1306_H
#define OLED_SSD1306_H

#include "stm32h7xx_hal.h"

typedef struct
{
  I2C_HandleTypeDef *hi2c;
  uint16_t address;
  uint8_t width;
  uint8_t height;
  uint8_t pages;
} OLED_SSD1306_HandleTypeDef;

/* Bring-up state: 1=argument setup, 2=address ACK, 3=commands sent,
   4=display cleared. */
extern volatile uint8_t OLED_SSD1306_Stage;

HAL_StatusTypeDef OLED_SSD1306_Init(OLED_SSD1306_HandleTypeDef *oled,
                                    I2C_HandleTypeDef *hi2c,
                                    uint8_t address7);
HAL_StatusTypeDef OLED_SSD1306_Clear(OLED_SSD1306_HandleTypeDef *oled);
HAL_StatusTypeDef OLED_SSD1306_ShowChar(OLED_SSD1306_HandleTypeDef *oled,
                                        uint8_t line,
                                        uint8_t column,
                                        char character);
HAL_StatusTypeDef OLED_SSD1306_ShowString(OLED_SSD1306_HandleTypeDef *oled,
                                          uint8_t line,
                                          uint8_t column,
                                          const char *string);
HAL_StatusTypeDef OLED_SSD1306_ShowNum(OLED_SSD1306_HandleTypeDef *oled,
                                       uint8_t line,
                                       uint8_t column,
                                       uint32_t number,
                                       uint8_t length);
HAL_StatusTypeDef OLED_SSD1306_ShowSignedNum(OLED_SSD1306_HandleTypeDef *oled,
                                             uint8_t line,
                                             uint8_t column,
                                             int32_t number,
                                             uint8_t length);
HAL_StatusTypeDef OLED_SSD1306_ShowHexNum(OLED_SSD1306_HandleTypeDef *oled,
                                          uint8_t line,
                                          uint8_t column,
                                          uint32_t number,
                                          uint8_t length);
HAL_StatusTypeDef OLED_SSD1306_ShowBinNum(OLED_SSD1306_HandleTypeDef *oled,
                                          uint8_t line,
                                          uint8_t column,
                                          uint32_t number,
                                          uint8_t length);
HAL_StatusTypeDef OLED_SSD1306_ShowStartupScreen(OLED_SSD1306_HandleTypeDef *oled);

#endif /* OLED_SSD1306_H */
