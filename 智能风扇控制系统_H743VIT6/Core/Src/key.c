#include "key.h"
#include "main.h"

#define KEY_NUM            3U
#define KEY_DEBOUNCE_MS    20U

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t      pin;
  KeyEvent_t    event;
  uint8_t       raw;        /* 最近一次采样电平          */
  uint8_t       stable;     /* 消抖后的稳定电平（1 抬起）*/
  uint32_t      change_ms;  /* 电平变化时刻              */
} KeyCtx_t;

static KeyCtx_t s_keys[KEY_NUM] =
{
  { KEY_UP_GPIO_Port,    KEY_UP_Pin,    KEY_EVT_UP,     1U, 1U, 0U },
  { KEY_DOWN_GPIO_Port,  KEY_DOWN_Pin,  KEY_EVT_DOWN,   1U, 1U, 0U },
  { KEY_MODE_GPIO_Port,  KEY_MODE_Pin,  KEY_EVT_MODE,   1U, 1U, 0U }
};

void Key_Init(void)
{
  uint8_t i;

  for (i = 0U; i < KEY_NUM; i++)
  {
    s_keys[i].raw       = 1U;
    s_keys[i].stable    = 1U;
    s_keys[i].change_ms = HAL_GetTick();
  }
}

/**
  * @brief 按键扫描（状态机消抖，只在稳定按下沿产生一次事件）
  */
KeyEvent_t Key_Scan(void)
{
  uint32_t now = HAL_GetTick();
  KeyEvent_t result = KEY_EVT_NONE;
  uint8_t i;
  uint8_t level;

  for (i = 0U; i < KEY_NUM; i++)
  {
    level = (HAL_GPIO_ReadPin(s_keys[i].port, s_keys[i].pin) == GPIO_PIN_SET) ? 1U : 0U;

    if (level != s_keys[i].raw)
    {
      s_keys[i].raw       = level;
      s_keys[i].change_ms = now;
    }
    else if ((uint32_t)(now - s_keys[i].change_ms) >= KEY_DEBOUNCE_MS)
    {
      if (level != s_keys[i].stable)
      {
        s_keys[i].stable = level;
        if (level == 0U)
        {
          result = s_keys[i].event;   /* 按下沿 */
        }
      }
    }
  }

  return result;
}