#ifndef FAN_MOTOR_H
#define FAN_MOTOR_H

#include "stm32h7xx_hal.h"

/* TB6612 驱动直流风机：PWMA 20kHz，占空比以千分比表示 (0~1000) */
void     Fan_Init(TIM_HandleTypeDef *htim);
void     Fan_SetDuty(uint16_t permille);
uint16_t Fan_GetDuty(void);
void     Fan_SetDirection(uint8_t forward);
void     Fan_Enable(uint8_t enable);

#endif /* FAN_MOTOR_H */