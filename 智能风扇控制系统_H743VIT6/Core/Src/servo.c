#include "servo.h"
#include "main.h"

/* SG90 舵机：20ms 周期，0.5ms~2.5ms 对应 0~180°
   TIM2 计数频率 1MHz，故脉宽计数值 = 脉宽微秒数 */
#define SERVO_MIN_PULSE_US   500U
#define SERVO_MAX_PULSE_US   2500U
#define SERVO_PULSE_RANGE_US (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US)
#define SERVO_CENTER_ANGLE   90U

static TIM_HandleTypeDef *s_htim = NULL;
static uint8_t s_angle = SERVO_CENTER_ANGLE;

void Servo_Init(TIM_HandleTypeDef *htim)
{
  s_htim = htim;
  if (s_htim == NULL)
  {
    return;
  }

  (void)HAL_TIM_PWM_Start(s_htim, TIM_CHANNEL_1);
  Servo_SetAngle(SERVO_CENTER_ANGLE);
}

void Servo_SetAngle(uint8_t angle)
{
  uint32_t pulse;

  if (s_htim == NULL)
  {
    return;
  }
  if (angle > 180U)
  {
    angle = 180U;
  }

  pulse = SERVO_MIN_PULSE_US +
          ((uint32_t)angle * SERVO_PULSE_RANGE_US) / 180U;

  __HAL_TIM_SET_COMPARE(s_htim, TIM_CHANNEL_1, pulse);
  s_angle = angle;
}

uint8_t Servo_GetAngle(void)
{
  return s_angle;
}