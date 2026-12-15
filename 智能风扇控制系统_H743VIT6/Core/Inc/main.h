/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   基于STM32H743VIT6的智能风扇模拟控制系统
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
extern I2C_HandleTypeDef hi2c4;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim6;
/* USER CODE END ET */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* Private defines -----------------------------------------------------------*/
/* ---------- OLED SSD1306 : 硬件I2C4 ---------- */
#define OLED_SCL_Pin            GPIO_PIN_12
#define OLED_SCL_GPIO_Port      GPIOD
#define OLED_SDA_Pin            GPIO_PIN_13
#define OLED_SDA_GPIO_Port      GPIOD

/* ---------- TB6612 直流电机驱动（风扇） ---------- */
#define TB6612_PWMA_Pin         GPIO_PIN_8      /* TIM1_CH1 */
#define TB6612_PWMA_GPIO_Port   GPIOA
#define TB6612_AIN1_Pin         GPIO_PIN_2
#define TB6612_AIN1_GPIO_Port   GPIOA
#define TB6612_AIN2_Pin         GPIO_PIN_1
#define TB6612_AIN2_GPIO_Port   GPIOA
#define TB6612_STBY_Pin         GPIO_PIN_1
#define TB6612_STBY_GPIO_Port   GPIOE

/* ---------- HC-SR04 超声波 ---------- */
#define SR04_TRIG_Pin           GPIO_PIN_2
#define SR04_TRIG_GPIO_Port     GPIOB
#define SR04_ECHO_Pin           GPIO_PIN_1
#define SR04_ECHO_GPIO_Port     GPIOB
#define SR04_ECHO_EXTI_IRQn     EXTI1_IRQn

/* ---------- SG90 舵机（TIM2_CH1，50Hz） ---------- */
#define SERVO_PWM_Pin           GPIO_PIN_0
#define SERVO_PWM_GPIO_Port     GPIOA

/* ---------- 按键（低电平有效）：K+ 加档 / K- 减档 / MODE 自动-手动 ---------- */
#define KEY_UP_Pin              GPIO_PIN_0      /* K+  加档 */
#define KEY_UP_GPIO_Port        GPIOC
#define KEY_DOWN_Pin            GPIO_PIN_2      /* K-  减档 */
#define KEY_DOWN_GPIO_Port      GPIOC
#define KEY_MODE_Pin            GPIO_PIN_3      /* MODE 自动/手动切换 */
#define KEY_MODE_GPIO_Port      GPIOC

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */