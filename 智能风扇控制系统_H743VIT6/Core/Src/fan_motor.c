#include "fan_motor.h"
#include "main.h"

#define FAN_DUTY_FULL   1000U

static TIM_HandleTypeDef *s_htim = NULL;
static uint16_t s_duty = 0U;
static uint8_t  s_forward = 1U;
static uint8_t  s_enabled = 0U;

static void Fan_ApplyDirection(void)
{
  if (s_forward != 0U)
  {
    /* AIN1=1, AIN2=0 -> 正转（出风） */
    HAL_GPIO_WritePin(TB6612_AIN1_GPIO_Port, TB6612_AIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(TB6612_AIN2_GPIO_Port, TB6612_AIN2_Pin, GPIO_PIN_RESET);
  }
  else
  {
    HAL_GPIO_WritePin(TB6612_AIN1_GPIO_Port, TB6612_AIN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(TB6612_AIN2_GPIO_Port, TB6612_AIN2_Pin, GPIO_PIN_SET);
  }
}

void Fan_Init(TIM_HandleTypeDef *htim)
{
  s_htim = htim;
  if (s_htim == NULL)
  {
    return;
  }

  /* 先保持停机、方向确定，再启动 PWM 与使能，避免上电抖动 */
  HAL_GPIO_WritePin(TB6612_STBY_GPIO_Port, TB6612_STBY_Pin, GPIO_PIN_RESET);
  s_forward = 1U;
  Fan_ApplyDirection();
  Fan_SetDuty(0U);

  (void)HAL_TIM_PWM_Start(s_htim, TIM_CHANNEL_1);

  HAL_GPIO_WritePin(TB6612_STBY_GPIO_Port, TB6612_STBY_Pin, GPIO_PIN_SET);
  s_enabled = 1U;
}

void Fan_SetDuty(uint16_t permille)
{
  uint32_t period;
  uint32_t compare;

  if (s_htim == NULL)
  {
    return;
  }
  if (permille > FAN_DUTY_FULL)
  {
    permille = FAN_DUTY_FULL;
  }
  s_duty = permille;

  period  = __HAL_TIM_GET_AUTORELOAD(s_htim);
  compare = ((period + 1U) * (uint32_t)permille) / FAN_DUTY_FULL;
  if (compare > period)
  {
    compare = period;
  }
  __HAL_TIM_SET_COMPARE(s_htim, TIM_CHANNEL_1, compare);
}

uint16_t Fan_GetDuty(void)
{
  return s_duty;
}

void Fan_SetDirection(uint8_t forward)
{
  s_forward = (forward != 0U) ? 1U : 0U;
  Fan_ApplyDirection();
}

void Fan_Enable(uint8_t enable)
{
  s_enabled = (enable != 0U) ? 1U : 0U;
  HAL_GPIO_WritePin(TB6612_STBY_GPIO_Port, TB6612_STBY_Pin,
                    (s_enabled != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}