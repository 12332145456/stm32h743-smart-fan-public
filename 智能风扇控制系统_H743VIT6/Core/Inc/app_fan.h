#ifndef APP_FAN_H
#define APP_FAN_H

#include "stm32h7xx_hal.h"

/* 智能风扇应用层：模式管理、距离分档、摆头调度、显示与人机交互 */
void App_Init(void);
void App_Task(void);

#endif /* APP_FAN_H */