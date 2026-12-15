#include "oled_ssd1306.h"
#include "oled_font.h"

#define OLED_SSD1306_WIDTH       128U
#define OLED_SSD1306_HEIGHT      64U
#define OLED_SSD1306_PAGES       (OLED_SSD1306_HEIGHT / 8U)
#define OLED_SSD1306_TIMEOUT     100U
#define OLED_SSD1306_CHUNK       16U
#define OLED_SSD1306_FIRST_ASCII 32U
#define OLED_SSD1306_LAST_ASCII  126U

volatile uint8_t OLED_SSD1306_Stage = 0U;

static HAL_StatusTypeDef OLED_Write(OLED_SSD1306_HandleTypeDef *oled,
                                    uint8_t control,
                                    const uint8_t *data,
                                    uint16_t length)
{
  uint8_t packet[OLED_SSD1306_CHUNK + 1U];
  uint16_t offset = 0U;
  uint16_t count;
  uint16_t i;

  while (offset < length)
  {
    count = (uint16_t)(length - offset);
    if (count > OLED_SSD1306_CHUNK)
    {
      count = OLED_SSD1306_CHUNK;
    }

    packet[0] = control;
    for (i = 0U; i < count; ++i)
    {
      packet[i + 1U] = data[offset + i];
    }

    if (HAL_I2C_Master_Transmit(oled->hi2c,
                                oled->address,
                                packet,
                                (uint16_t)(count + 1U),
                                OLED_SSD1306_TIMEOUT) != HAL_OK)
    {
      return HAL_ERROR;
    }
    offset = (uint16_t)(offset + count);
  }
  return HAL_OK;
}

static HAL_StatusTypeDef OLED_WriteCommands(OLED_SSD1306_HandleTypeDef *oled,
                                            const uint8_t *commands,
                                            uint16_t length)
{
  uint8_t packet[2];
  uint16_t i;

  /* Send one command per transaction for compatibility with common SSD1306
     modules and the original reference driver. */
  packet[0] = 0x00U;
  for (i = 0U; i < length; ++i)
  {
    packet[1] = commands[i];
    if (HAL_I2C_Master_Transmit(oled->hi2c, oled->address, packet,
                                sizeof(packet), OLED_SSD1306_TIMEOUT) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

static HAL_StatusTypeDef OLED_WriteData(OLED_SSD1306_HandleTypeDef *oled,
                                        const uint8_t *data,
                                        uint16_t length)
{
  return OLED_Write(oled, 0x40U, data, length);
}

static HAL_StatusTypeDef OLED_SetPageColumn(OLED_SSD1306_HandleTypeDef *oled,
                                            uint8_t page,
                                            uint8_t column)
{
  uint8_t commands[3];

  if (page >= oled->pages || column >= oled->width)
  {
    return HAL_ERROR;
  }

  commands[0] = (uint8_t)(0xB0U | page);
  commands[1] = (uint8_t)(0x00U | (column & 0x0FU));
  commands[2] = (uint8_t)(0x10U | ((column >> 4U) & 0x0FU));
  return OLED_WriteCommands(oled, commands, sizeof(commands));
}

static HAL_StatusTypeDef OLED_CheckTextArea(uint8_t line,
                                            uint8_t column,
                                            uint8_t characters)
{
  if (line < 1U || line > 4U || column < 1U || column > 16U ||
      characters == 0U || characters > (uint8_t)(17U - column))
  {
    return HAL_ERROR;
  }
  return HAL_OK;
}

static uint32_t OLED_Pow10(uint8_t exponent)
{
  uint32_t result = 1U;

  while (exponent > 0U)
  {
    result *= 10U;
    --exponent;
  }
  return result;
}

static HAL_StatusTypeDef OLED_ShowGlyph(OLED_SSD1306_HandleTypeDef *oled,
                                        uint8_t line,
                                        uint8_t column,
                                        char character)
{
  const uint8_t *glyph;
  uint8_t page;
  uint8_t data[8];
  uint8_t i;

  if (OLED_CheckTextArea(line, column, 1U) != HAL_OK ||
      (uint8_t)character < OLED_SSD1306_FIRST_ASCII ||
      (uint8_t)character > OLED_SSD1306_LAST_ASCII)
  {
    return HAL_ERROR;
  }

  page = (uint8_t)((line - 1U) * 2U);
  glyph = OLED_F8x16[(uint8_t)character - OLED_SSD1306_FIRST_ASCII];

  if (OLED_SetPageColumn(oled, page, (uint8_t)((column - 1U) * 8U)) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < 8U; ++i)
  {
    data[i] = glyph[i];
  }
  if (OLED_WriteData(oled, data, sizeof(data)) != HAL_OK)
  {
    return HAL_ERROR;
  }

  if (OLED_SetPageColumn(oled, (uint8_t)(page + 1U),
                         (uint8_t)((column - 1U) * 8U)) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < 8U; ++i)
  {
    data[i] = glyph[i + 8U];
  }
  return OLED_WriteData(oled, data, sizeof(data));
}

HAL_StatusTypeDef OLED_SSD1306_Init(OLED_SSD1306_HandleTypeDef *oled,
                                    I2C_HandleTypeDef *hi2c,
                                    uint8_t address7)
{
  static const uint8_t init_commands[] = {
    0xAEU,             /* Display off */
    0xD5U, 0x80U,      /* Display clock divide */
    0xA8U, 0x3FU,      /* Multiplex 1/64: 128x64 */
    0xD3U, 0x00U,      /* Display offset */
    0x40U,             /* Start line 0 */
    0x8DU, 0x14U,      /* Internal charge pump */
    0x20U, 0x02U,      /* Page addressing mode */
    0xA1U,             /* Segment remap */
    0xC8U,             /* COM scan reverse */
    0xDAU, 0x12U,      /* COM pins for 128x64 */
    0x81U, 0xCFU,      /* Contrast */
    0xD9U, 0xF1U,      /* Pre-charge */
    0xDBU, 0x30U,      /* VCOMH */
    0xA4U,             /* Resume RAM display */
    0xA6U,             /* Normal display */
    0xAFU              /* Display on */
  };

  if (oled == NULL || hi2c == NULL || address7 > 0x7FU)
  {
    return HAL_ERROR;
  }

  oled->hi2c = hi2c;
  oled->address = (uint16_t)(address7 << 1U);
  oled->width = OLED_SSD1306_WIDTH;
  oled->height = OLED_SSD1306_HEIGHT;
  oled->pages = OLED_SSD1306_PAGES;
  OLED_SSD1306_Stage = 1U;

  HAL_Delay(100U);
  if (HAL_I2C_IsDeviceReady(oled->hi2c, oled->address, 3U,
                            OLED_SSD1306_TIMEOUT) != HAL_OK)
  {
    return HAL_ERROR;
  }
  OLED_SSD1306_Stage = 2U;

  if (OLED_WriteCommands(oled, init_commands, sizeof(init_commands)) != HAL_OK)
  {
    return HAL_ERROR;
  }
  OLED_SSD1306_Stage = 3U;
  if (OLED_SSD1306_Clear(oled) != HAL_OK)
  {
    return HAL_ERROR;
  }
  OLED_SSD1306_Stage = 4U;
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_Clear(OLED_SSD1306_HandleTypeDef *oled)
{
  uint8_t zeroes[OLED_SSD1306_WIDTH];
  uint16_t i;
  uint8_t page;

  if (oled == NULL || oled->hi2c == NULL)
  {
    return HAL_ERROR;
  }

  for (i = 0U; i < OLED_SSD1306_WIDTH; ++i)
  {
    zeroes[i] = 0U;
  }
  for (page = 0U; page < oled->pages; ++page)
  {
    if (OLED_SetPageColumn(oled, page, 0U) != HAL_OK ||
        OLED_WriteData(oled, zeroes, sizeof(zeroes)) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_ShowChar(OLED_SSD1306_HandleTypeDef *oled,
                                        uint8_t line,
                                        uint8_t column,
                                        char character)
{
  if (oled == NULL || oled->hi2c == NULL)
  {
    return HAL_ERROR;
  }
  return OLED_ShowGlyph(oled, line, column, character);
}

HAL_StatusTypeDef OLED_SSD1306_ShowString(OLED_SSD1306_HandleTypeDef *oled,
                                          uint8_t line,
                                          uint8_t column,
                                          const char *string)
{
  uint16_t length = 0U;
  uint16_t i;

  if (oled == NULL || oled->hi2c == NULL || string == NULL)
  {
    return HAL_ERROR;
  }
  while (string[length] != '\0' && length < 17U)
  {
    ++length;
  }
  if (length == 0U || length > 16U ||
      OLED_CheckTextArea(line, column, (uint8_t)length) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < length; ++i)
  {
    if (OLED_ShowGlyph(oled, line, (uint8_t)(column + i), string[i]) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_ShowNum(OLED_SSD1306_HandleTypeDef *oled,
                                       uint8_t line,
                                       uint8_t column,
                                       uint32_t number,
                                       uint8_t length)
{
  uint8_t i;

  if (oled == NULL || length == 0U || length > 10U ||
      OLED_CheckTextArea(line, column, length) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < length; ++i)
  {
    uint32_t divisor = OLED_Pow10((uint8_t)(length - i - 1U));
    char digit = (char)('0' + (number / divisor) % 10U);
    if (OLED_ShowGlyph(oled, line, (uint8_t)(column + i), digit) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_ShowSignedNum(OLED_SSD1306_HandleTypeDef *oled,
                                             uint8_t line,
                                             uint8_t column,
                                             int32_t number,
                                             uint8_t length)
{
  uint32_t magnitude;
  uint8_t i;
  char sign;

  if (oled == NULL || length == 0U || length > 10U || column < 1U ||
      line < 1U || line > 4U || column > 16U ||
      length >= (uint8_t)(17U - column))
  {
    return HAL_ERROR;
  }
  sign = (number < 0) ? '-' : '+';
  magnitude = (number < 0) ? (0U - (uint32_t)number) : (uint32_t)number;
  if (OLED_ShowGlyph(oled, line, column, sign) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < length; ++i)
  {
    uint32_t divisor = OLED_Pow10((uint8_t)(length - i - 1U));
    char digit = (char)('0' + (magnitude / divisor) % 10U);
    if (OLED_ShowGlyph(oled, line, (uint8_t)(column + i + 1U), digit) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_ShowHexNum(OLED_SSD1306_HandleTypeDef *oled,
                                          uint8_t line,
                                          uint8_t column,
                                          uint32_t number,
                                          uint8_t length)
{
  static const char digits[] = "0123456789ABCDEF";
  uint8_t i;

  if (oled == NULL || length == 0U || length > 8U ||
      OLED_CheckTextArea(line, column, length) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < length; ++i)
  {
    uint8_t shift = (uint8_t)((length - i - 1U) * 4U);
    if (OLED_ShowGlyph(oled, line, (uint8_t)(column + i),
                       digits[(number >> shift) & 0x0FU]) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_ShowBinNum(OLED_SSD1306_HandleTypeDef *oled,
                                          uint8_t line,
                                          uint8_t column,
                                          uint32_t number,
                                          uint8_t length)
{
  uint8_t i;

  if (oled == NULL || length == 0U || length > 16U ||
      OLED_CheckTextArea(line, column, length) != HAL_OK)
  {
    return HAL_ERROR;
  }
  for (i = 0U; i < length; ++i)
  {
    uint8_t shift = (uint8_t)(length - i - 1U);
    char bit = (char)('0' + ((number >> shift) & 0x01U));
    if (OLED_ShowGlyph(oled, line, (uint8_t)(column + i), bit) != HAL_OK)
    {
      return HAL_ERROR;
    }
  }
  return HAL_OK;
}

HAL_StatusTypeDef OLED_SSD1306_ShowStartupScreen(OLED_SSD1306_HandleTypeDef *oled)
{
  return OLED_SSD1306_ShowString(oled, 4U, 6U, "OLED OK");
}
