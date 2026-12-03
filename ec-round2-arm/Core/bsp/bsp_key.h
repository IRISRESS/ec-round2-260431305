/* bsp_key.h */
#ifndef BSP_KEY_H
#define BSP_KEY_H

#include <stdint.h>

void    BSP_KEY_Init(void);
uint8_t BSP_KEY_IsPressed(void);      /* 当前电平按下 */
uint8_t BSP_KEY_ScanEvent(void);      /* 返回1表示检测到一次"按下"事件（已消抖） */

#endif /* BSP_KEY_H */
