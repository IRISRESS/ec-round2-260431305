/* app_selftest.h */
#ifndef APP_SELFTEST_H
#define APP_SELFTEST_H

#include <stdint.h>

void App_SelfTest_Init(void);
void App_SelfTest_Task1ms(void);   /* 在1ms节拍里调用 */
void App_SelfTest_Loop(void);      /* 主循环里调用，处理按键/打印 */

#endif /* APP_SELFTEST_H */
