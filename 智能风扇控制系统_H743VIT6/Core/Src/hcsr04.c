#include "hcsr04.h"
#include "bsp_time.h"
#include "main.h"

#define SR04_TIMEOUT_US      30000U    /* 30ms 约对应 5m，超出视为无回波 */
#define SR04_TRIG_PULSE_US   12U       /* 手册要求 >10us */
#define SR04_MIN_VALID_US    100U      /* 小于 1.7cm 视为干扰 */
#define SR04_MAX_VALID_US    25000U    /* 大于 4.3m 视为越界 */

static volatile uint32_t s_rise_cycles;
static volatile uint32_t s_width_cycles;
static volatile uint8_t  s_wait_fall;
static volatile uint8_t  s_armed;
static volatile uint8_t  s_done;

void HCSR04_Init(void)
{
  s_wait_fall   = 0U;
  s_armed       = 0U;
  s_done        = 0U;
  s_width_cycles = 0U;

  HAL_GPIO_WritePin(SR04_TRIG_GPIO_Port, SR04_TRIG_Pin, GPIO_PIN_RESET);
}

/**
  * @brief Echo 双边沿中断处理：上升沿记录起点，下降沿计算脉宽
  */
void HCSR04_EchoISR(void)
{
  uint32_t now = DWT->CYCCNT;

  if (s_wait_fall == 0U)
  {
    /* 只有在本轮已经触发、且尚未收到上升沿时才接受，抑制噪声与串扰 */
    if (s_armed == 1U)
    {
      s_rise_cycles = now;
      s_wait_fall   = 1U;
      s_armed       = 0U;
    }
  }
  else
  {
    s_width_cycles = now - s_rise_cycles;   /* 无符号相减，自动处理 32 位回绕 */
    s_wait_fall    = 0U;
    s_done         = 1U;
  }
}

/**
  * @brief 触发一次测距
  * @param mm 测得距离（毫米）
  * @retval 1 成功；0 无回波或数据无效
  */
uint8_t HCSR04_MeasureMm(uint16_t *mm)
{
  uint32_t start;
  uint32_t echo_us;
  uint32_t distance_mm;

  if (mm == NULL)
  {
    return 0U;
  }

  s_done      = 0U;
  s_wait_fall = 0U;
  s_armed     = 1U;

  /* 触发信号：>10us 高电平 */
  HAL_GPIO_WritePin(SR04_TRIG_GPIO_Port, SR04_TRIG_Pin, GPIO_PIN_SET);
  BSP_DelayUs(SR04_TRIG_PULSE_US);
  HAL_GPIO_WritePin(SR04_TRIG_GPIO_Port, SR04_TRIG_Pin, GPIO_PIN_RESET);

  /* 等待回波高电平结束 */
  start = DWT->CYCCNT;
  while (s_done == 0U)
  {
    if (BSP_CyclesToUs(DWT->CYCCNT - start) > SR04_TIMEOUT_US)
    {
      s_armed = 0U;
      s_wait_fall = 0U;
      return 0U;
    }
  }

  echo_us = BSP_CyclesToUs(s_width_cycles);
  if ((echo_us < SR04_MIN_VALID_US) || (echo_us > SR04_MAX_VALID_US))
  {
    return 0U;
  }

  /* d(mm) = t(us) * 343 / 2000 * 10 = t * 1715 / 10000，四舍五入 */
  distance_mm = (echo_us * 1715U + 5000U) / 10000U;
  *mm = (uint16_t)distance_mm;
  return 1U;
}