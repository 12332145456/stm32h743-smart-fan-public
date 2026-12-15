#ifndef SERVO_H
#define SERVO_H

#include "stm32h7xx_hal.h"

void    Servo_Init(TIM_HandleTypeDef *htim);
void    Servo_SetAngle(uint8_t angle);
uint8_t Servo_GetAngle(void);

#endif /* SERVO_H */