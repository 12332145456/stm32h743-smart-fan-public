#include "app_fan.h"
#include "main.h"
#include "oled_app.h"
#include "hcsr04.h"
#include "servo.h"
#include "fan_motor.h"
#include "key.h"

#include <stdio.h>
#include <string.h>

/* ---------------- 参数配置 ---------------- */
#define DIST_FAR_MM          1300U     /* 大于 130cm：认为无人        */
#define HYSTERESIS_MM        40U       /* 档位回差 4cm                */
#define SWEEP_MIN_ANGLE      40
#define SWEEP_MAX_ANGLE      140
#define SERVO_CENTER         90

#define MEASURE_PERIOD_MS    60U
#define KEY_PERIOD_MS        10U
#define SERVO_PERIOD_MS      20U
#define CONTROL_PERIOD_MS    50U
#define DISPLAY_PERIOD_MS    200U

/* 档位 -> 占空比（千分比） */
static const uint16_t k_gear_duty[5] = { 0U, 280U, 500U, 750U, 1000U };

/* 档位来源 */
typedef enum
{
  MODE_AUTO = 0,      /* 按距离自动分档 */
  MODE_MANUAL         /* 按键给定固定档 */
} FanMode_t;

/* 状态机：只有待机与运行两个状态 */
typedef enum
{
  ST_IDLE = 0,        /* 无人：停机、舵机回中 */
  ST_RUN              /* 有人：按档位送风、摆头 */
} FanState_t;

/* ---------------- 内部状态 ---------------- */
static FanMode_t  s_mode        = MODE_AUTO;
static FanState_t s_state       = ST_IDLE;
static uint8_t    s_gear        = 0U;      /* 当前输出档位 0~4 */
static uint8_t    s_manual_gear = 2U;      /* 手动模式的档位    */
static uint8_t    s_sweep_dir   = 1U;      /* 摆头方向 1:向右 0:向左 */
static int16_t    s_servo_angle = SERVO_CENTER;
static uint8_t    s_sweep_on    = 1U;      /* 摆头使能（上电默认开）*/

static uint16_t   s_dist_mm     = 4000U;   /* 滤波后距离 */
static uint8_t    s_dist_valid  = 0U;
static uint16_t   s_filter_mm   = 0U;
static uint8_t    s_filter_init = 0U;
static uint16_t   s_raw[5]      = {0U};
static uint8_t    s_raw_idx     = 0U;
static uint8_t    s_raw_cnt     = 0U;
static uint8_t    s_miss_cnt    = 0U;

static uint32_t   s_last_measure = 0U;
static uint32_t   s_last_key     = 0U;
static uint32_t   s_last_servo   = 0U;
static uint32_t   s_last_control = 0U;
static uint32_t   s_last_display = 0U;

/* ---------------- 工具函数 ---------------- */
static uint16_t App_Median(void)
{
  uint16_t tmp[5];
  uint8_t i;
  uint8_t j;
  uint16_t key;

  if (s_raw_cnt == 0U)
  {
    return 0U;
  }

  for (i = 0U; i < s_raw_cnt; i++)
  {
    tmp[i] = s_raw[i];
  }
  for (i = 1U; i < s_raw_cnt; i++)
  {
    key = tmp[i];
    j = i;
    while ((j > 0U) && (tmp[j - 1U] > key))
    {
      tmp[j] = tmp[j - 1U];
      j--;
    }
    tmp[j] = key;
  }
  return tmp[s_raw_cnt / 2U];
}

static uint8_t App_PersonDetected(void)
{
  return ((s_dist_valid != 0U) && (s_dist_mm <= DIST_FAR_MM)) ? 1U : 0U;
}

/**
  * @brief 距离 -> 档位（不含回差）
  */
static uint8_t App_GearByDistance(uint16_t mm)
{
  if (mm < 400U)  { return 4U; }
  if (mm < 700U)  { return 3U; }
  if (mm < 1000U) { return 2U; }
  return 1U;
}

/**
  * @brief 带 4cm 回差的距离分档，避免临界点档位抖动
  */
static uint8_t App_GearWithHysteresis(uint16_t mm)
{
  uint16_t adj = mm;
  uint8_t gear = App_GearByDistance(mm);

  if (gear > s_gear)
  {
    adj = (uint16_t)(mm + HYSTERESIS_MM);      /* 升档需要更近才生效 */
  }
  else if (gear < s_gear)
  {
    adj = (mm > HYSTERESIS_MM) ? (uint16_t)(mm - HYSTERESIS_MM) : 0U;
  }

  return App_GearByDistance(adj);
}

static void App_ShowLine(uint8_t line, const char *text)
{
  char buf[17];
  uint8_t i = 0U;

  while ((text[i] != '\0') && (i < 16U))
  {
    buf[i] = text[i];
    i++;
  }
  while (i < 16U)
  {
    buf[i] = ' ';
    i++;
  }
  buf[16] = '\0';

  (void)OLED_App_ShowString(line, 1U, buf);
}

/* ---------------- 测距与滤波 ---------------- */
static void App_Measure(void)
{
  uint16_t mm = 0U;
  uint16_t median;

  if (HCSR04_MeasureMm(&mm) != 0U)
  {
    s_raw[s_raw_idx] = mm;
    s_raw_idx = (uint8_t)((s_raw_idx + 1U) % 5U);
    if (s_raw_cnt < 5U)
    {
      s_raw_cnt++;
    }

    median = App_Median();
    if (s_filter_init == 0U)
    {
      s_filter_mm   = median;
      s_filter_init = 1U;
    }
    else
    {
      /* 一阶低通：new = 0.7*old + 0.3*median */
      s_filter_mm = (uint16_t)(((uint32_t)s_filter_mm * 7U + (uint32_t)median * 3U) / 10U);
    }

    s_dist_mm    = s_filter_mm;
    s_dist_valid = 1U;
    s_miss_cnt   = 0U;
  }
  else
  {
    if (s_miss_cnt < 255U)
    {
      s_miss_cnt++;
    }
    if (s_miss_cnt >= 3U)
    {
      s_dist_valid  = 0U;
      s_dist_mm     = 4000U;      /* 无回波：视为超出量程 */
      s_filter_init = 0U;
      s_raw_cnt     = 0U;
      s_raw_idx     = 0U;
    }
  }
}

/* ---------------- 状态机 ---------------- */
static void App_UpdateState(void)
{
  if (App_PersonDetected() != 0U)
  {
    s_state = ST_RUN;
  }
  else
  {
    s_state = ST_IDLE;
  }
}

/**
  * @brief 档位决策：AUTO 按距离分档，MANUAL 用按键给定的档位
  */
static void App_UpdateGear(void)
{
  uint8_t target = 0U;

  if (s_state == ST_RUN)
  {
    if (s_mode == MODE_MANUAL)
    {
      target = s_manual_gear;
    }
    else
    {
      target = App_GearWithHysteresis(s_dist_mm);
    }
  }
  else
  {
    target = 0U;                 /* 无人：风机停转 */
  }

  s_gear = target;

  /* 单极性驱动：正转、占空比即档位对应值；0 档时拉低 STBY 待机 */
  if (s_gear > 0U)
  {
    Fan_Enable(1U);
    Fan_SetDuty(k_gear_duty[s_gear]);
  }
  else
  {
    Fan_SetDuty(0U);
    Fan_Enable(0U);
  }
}

/* ---------------- 舵机摆头 ---------------- */
static void App_ServoTask(void)
{
  uint8_t active = ((s_gear > 0U) && (s_sweep_on != 0U)) ? 1U : 0U;

  if (active != 0U)
  {
    int16_t step = (int16_t)(1 + s_gear);   /* 档位越高，摆头越快 */

    if (s_sweep_dir != 0U)
    {
      s_servo_angle = (int16_t)(s_servo_angle + step);
      if (s_servo_angle >= SWEEP_MAX_ANGLE)
      {
        s_servo_angle = SWEEP_MAX_ANGLE;
        s_sweep_dir   = 0U;
      }
    }
    else
    {
      s_servo_angle = (int16_t)(s_servo_angle - step);
      if (s_servo_angle <= SWEEP_MIN_ANGLE)
      {
        s_servo_angle = SWEEP_MIN_ANGLE;
        s_sweep_dir   = 1U;
      }
    }
  }
  else
  {
    /* 待机时缓慢回到中位 */
    if (s_servo_angle < SERVO_CENTER)
    {
      s_servo_angle = (int16_t)(s_servo_angle + 2);
    }
    else if (s_servo_angle > SERVO_CENTER)
    {
      s_servo_angle = (int16_t)(s_servo_angle - 2);
    }
  }

  Servo_SetAngle((uint8_t)s_servo_angle);
}

/* ---------------- 按键处理：K+ / K- 调速，MODE 切换来源 ---------------- */
static void App_HandleKey(KeyEvent_t evt)
{
  switch (evt)
  {
    case KEY_EVT_UP:
      if (s_manual_gear < 4U)
      {
        s_manual_gear++;
      }
      s_mode = MODE_MANUAL;
      break;

    case KEY_EVT_DOWN:
      if (s_manual_gear > 1U)
      {
        s_manual_gear--;
      }
      s_mode = MODE_MANUAL;
      break;

    case KEY_EVT_MODE:
      s_mode = (s_mode == MODE_AUTO) ? MODE_MANUAL : MODE_AUTO;
      break;

    default:
      break;
  }
}

/* ---------------- 显示 ---------------- */
static void App_UpdateDisplay(void)
{
  char line[20];
  char dist_str[6];
  const char *mode_str;

  if (s_dist_valid != 0U)
  {
    (void)snprintf(dist_str, sizeof(dist_str), "%3u", (unsigned)((s_dist_mm + 5U) / 10U));
  }
  else
  {
    (void)strcpy(dist_str, "---");
  }

  mode_str = (s_mode == MODE_MANUAL) ? "MANUAL" : "AUTO  ";

  (void)snprintf(line, sizeof(line), "SMART FAN %s", mode_str);
  App_ShowLine(1U, line);

  (void)snprintf(line, sizeof(line), "D:%scm", dist_str);
  App_ShowLine(2U, line);

  (void)snprintf(line, sizeof(line), "G:%u  PWM:%3u%%",
                 (unsigned)s_gear,
                 (unsigned)((k_gear_duty[s_gear] + 5U) / 10U));
  App_ShowLine(3U, line);

  (void)snprintf(line, sizeof(line), "ANG:%3u SWING:%s",
                 (unsigned)s_servo_angle,
                 (s_sweep_on != 0U) ? "ON" : "OFF");
  App_ShowLine(4U, line);
}

/* ---------------- 初始化与主任务 ---------------- */
void App_Init(void)
{
  uint32_t now = HAL_GetTick();

  s_mode        = MODE_AUTO;
  s_state       = ST_IDLE;
  s_gear        = 0U;
  s_manual_gear = 2U;
  s_sweep_dir   = 1U;
  s_sweep_on    = 1U;
  s_servo_angle = SERVO_CENTER;

  s_dist_mm     = 4000U;
  s_dist_valid  = 0U;
  s_filter_init = 0U;
  s_raw_cnt     = 0U;
  s_raw_idx     = 0U;
  s_miss_cnt    = 0U;

  s_last_measure = now;
  s_last_key     = now;
  s_last_servo   = now;
  s_last_control = now;
  s_last_display = now;

  Fan_SetDuty(0U);
  Fan_Enable(0U);
  Servo_SetAngle(SERVO_CENTER);
}

void App_Task(void)
{
  uint32_t now = HAL_GetTick();

  /* 1. 按键扫描 10ms */
  if ((uint32_t)(now - s_last_key) >= KEY_PERIOD_MS)
  {
    s_last_key = now;
    App_HandleKey(Key_Scan());
  }

  /* 2. 超声波测距 60ms */
  if ((uint32_t)(now - s_last_measure) >= MEASURE_PERIOD_MS)
  {
    s_last_measure = now;
    App_Measure();
  }

  /* 3. 舵机摆动 20ms */
  if ((uint32_t)(now - s_last_servo) >= SERVO_PERIOD_MS)
  {
    s_last_servo = now;
    App_ServoTask();
  }

  /* 4. 状态机与调速 50ms */
  if ((uint32_t)(now - s_last_control) >= CONTROL_PERIOD_MS)
  {
    s_last_control = now;
    App_UpdateState();
    App_UpdateGear();
  }

  /* 5. OLED 刷新 200ms */
  if ((uint32_t)(now - s_last_display) >= DISPLAY_PERIOD_MS)
  {
    s_last_display = now;
    App_UpdateDisplay();
  }
}