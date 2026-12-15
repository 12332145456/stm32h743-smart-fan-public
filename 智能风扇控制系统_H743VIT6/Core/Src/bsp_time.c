#include "bsp_time.h"

/**
  * @brief 使能 DWT 周期计数器（CPU 240MHz -> 1us = 240 个周期）
  */
void BSP_Time_Init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief 微秒级忙延时
  * @note  基于 DWT 计数器，不受 SysTick 中断影响，误差 < 1us
  */
void BSP_DelayUs(uint32_t us)
{
  uint32_t start = DWT->CYCCNT;
  uint32_t ticks = us * (SystemCoreClock / 1000000U);

  while ((DWT->CYCCNT - start) < ticks)
  {
  }
}

uint32_t BSP_GetCycles(void)
{
  return DWT->CYCCNT;
}

uint32_t BSP_CyclesToUs(uint32_t cycles)
{
  return cycles / (SystemCoreClock / 1000000U);
}