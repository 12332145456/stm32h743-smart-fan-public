#ifndef HCSR04_H
#define HCSR04_H

#include "stm32h7xx_hal.h"

/* HC-SR04 超声波测距：Trig 由 GPIO 输出 10us 脉冲，Echo 由 EXTI 双边沿
   中断配合 DWT 周期计数器测量高电平宽度 */
void    HCSR04_Init(void);
void    HCSR04_EchoISR(void);           /* 在 HAL_GPIO_EXTI_Callback 中调用 */
uint8_t HCSR04_MeasureMm(uint16_t *mm); /* 返回 1 表示本次测距有效 */

#endif /* HCSR04_H */