#ifndef BSP_TIME_H
#define BSP_TIME_H

#include "stm32h7xx_hal.h"

/* 基于 DWT 内核周期计数器的微秒级延时与时间戳 */
void     BSP_Time_Init(void);
void     BSP_DelayUs(uint32_t us);
uint32_t BSP_GetCycles(void);
uint32_t BSP_CyclesToUs(uint32_t cycles);

#endif /* BSP_TIME_H */