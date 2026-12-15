#include "oled_app.h"
#include "oled_ssd1306.h"

static OLED_SSD1306_HandleTypeDef oled_display;
volatile HAL_StatusTypeDef OLED_App_LastStatus = HAL_ERROR;
volatile uint8_t OLED_App_Stage = 0U;

HAL_StatusTypeDef OLED_App_Init(I2C_HandleTypeDef *hi2c)
{
  OLED_App_Stage = 1U;

  OLED_App_LastStatus = OLED_SSD1306_Init(&oled_display, hi2c, 0x3CU);
  if (OLED_App_LastStatus != HAL_OK)
  {
    return OLED_App_LastStatus;
  }
  OLED_App_Stage = 2U;
  OLED_App_LastStatus = OLED_SSD1306_ShowStartupScreen(&oled_display);
  if (OLED_App_LastStatus == HAL_OK)
  {
    OLED_App_Stage = 3U;
  }
  return OLED_App_LastStatus;
}

void OLED_App_Task(void)
{
  /* Main application scheduling point for sensors and communications. */
}

HAL_StatusTypeDef OLED_App_Clear(void)
{
  return OLED_SSD1306_Clear(&oled_display);
}

HAL_StatusTypeDef OLED_App_ShowChar(uint8_t line, uint8_t column, char character)
{
  return OLED_SSD1306_ShowChar(&oled_display, line, column, character);
}

HAL_StatusTypeDef OLED_App_ShowString(uint8_t line, uint8_t column, const char *string)
{
  return OLED_SSD1306_ShowString(&oled_display, line, column, string);
}

HAL_StatusTypeDef OLED_App_ShowNum(uint8_t line, uint8_t column,
                                   uint32_t number, uint8_t length)
{
  return OLED_SSD1306_ShowNum(&oled_display, line, column, number, length);
}

HAL_StatusTypeDef OLED_App_ShowSignedNum(uint8_t line, uint8_t column,
                                         int32_t number, uint8_t length)
{
  return OLED_SSD1306_ShowSignedNum(&oled_display, line, column, number, length);
}

HAL_StatusTypeDef OLED_App_ShowHexNum(uint8_t line, uint8_t column,
                                      uint32_t number, uint8_t length)
{
  return OLED_SSD1306_ShowHexNum(&oled_display, line, column, number, length);
}

HAL_StatusTypeDef OLED_App_ShowBinNum(uint8_t line, uint8_t column,
                                      uint32_t number, uint8_t length)
{
  return OLED_SSD1306_ShowBinNum(&oled_display, line, column, number, length);
}
