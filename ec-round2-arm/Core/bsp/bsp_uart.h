#ifndef BSP_UART_H
#define BSP_UART_H

#include <stdint.h>
#include <stdbool.h>
#include"usart.h"

#define UART_RX_RING_SIZE   256U    /* 必须是 2 的幂，方便用掩码取模 */

void BSP_UART_SendByte(uint8_t byte);
void BSP_UART_SendBuf(const uint8_t *buf, uint16_t len);
void BSP_UART_SendString(const char *str);
int  BSP_UART_Printf(const char *fmt, ...);   /* 返回实际写入长度，失败返回 <0 */

/* ---- 接收接口 ---- */
uint16_t BSP_UART_Available(void);
int      BSP_UART_ReadByte(uint8_t *byte);    /* 返回 0 成功，-1 无数据 */
int BSP_UART_ReadByte(uint8_t *byte);

/* ---- 供 HAL 回调或轮询调用 ---- */
void BSP_UART_RxCallback(uint8_t byte);       /* 中断收到 1 字节时调用 */

void    BSP_UART_Init(void);
void    BSP_UART_Poll(void);            /* 主循环里调用：出队并喂给解析器 */
uint16_t BSP_UART_GetRxOverflow(void);  /* 队列满时丢弃的字节数（调试/统计用） */

#endif /* BSP_UART_H */
