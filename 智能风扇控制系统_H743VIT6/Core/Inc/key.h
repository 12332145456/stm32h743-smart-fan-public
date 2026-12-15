#ifndef KEY_H
#define KEY_H

#include "stm32h7xx_hal.h"

typedef enum
{
  KEY_EVT_NONE = 0,   /* 无按键事件             */
  KEY_EVT_UP,         /* K+  ：档位加一         */
  KEY_EVT_DOWN,       /* K-  ：档位减一         */
  KEY_EVT_MODE        /* MODE：AUTO/MANUAL 切换 */
} KeyEvent_t;

void       Key_Init(void);
KeyEvent_t Key_Scan(void);   /* 建议每 10ms 调用一次，内部完成 20ms 消抖 */

#endif /* KEY_H */