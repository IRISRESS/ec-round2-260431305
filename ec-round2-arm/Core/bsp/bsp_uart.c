#include "bsp_uart.h"
#include "protocol.h"
#include "usart.h"
#include<stdio.h>
#include <string.h>
#include "bsp_pwm.h"
#include<stdlib.h>
#include<stdarg.h>
/* ==================== 环形缓冲 ==================== */
#ifndef UART_RX_RING_SIZE
#define UART_RX_RING_SIZE   256u
#endif
#define RING_MASK (UART_RX_RING_SIZE - 1U)

static volatile uint8_t  s_ring[UART_RX_RING_SIZE];
static volatile uint16_t s_head = 0;        /* 写指针（中断改） */
static volatile uint16_t s_tail = 0;        /* 读指针（主循环改） */
static volatile uint16_t s_overflow = 0;    /* 溢出丢弃计数 */

static uint8_t s_rx_byte;                   /* HAL 接收落点 */



/* 掩码取模（要求 SIZE 为 2 的幂） */
#define RING_MASK (UART_RX_RING_SIZE - 1U)

/* 重新挂起 1 字节中断接收 */
static void restart_rx(void)
{
    if (HAL_UART_GetState(&huart1) == HAL_UART_STATE_BUSY_RX) {
        (void)HAL_UART_AbortReceive(&huart1);
    }
    (void)HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
}



/* ==================== 初始化 ==================== */
void BSP_UART_Init(void)
{
    s_head = 0;
    s_tail = 0;
    s_overflow = 0;
    restart_rx();
}

/* ==================== 中断回调：只入队 ==================== */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        uint16_t next = (uint16_t)((s_head + 1U) & RING_MASK);
        if (next != s_tail) {
            s_ring[s_head] = s_rx_byte;
            s_head = next;
        } else {
            if (s_overflow < 0xFFFFU) s_overflow++;
        }
        /* 续命：只调一次 Receive_IT，不再额外 restart */
        (void)HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
    }
}

/* ==================== 错误回调 ==================== */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        __HAL_UART_CLEAR_OREFLAG(huart);
        __HAL_UART_CLEAR_NEFLAG(huart);
        __HAL_UART_CLEAR_FEFLAG(huart);
        __HAL_UART_CLEAR_PEFLAG(huart);
        restart_rx();
    }
}

/* ==================== 主循环出队 + 解析 ==================== */
void BSP_UART_Poll(void)
{
    /* 一次尽量清空队列，但设上限避免长期霸占主循环 */
    uint16_t budget = UART_RX_RING_SIZE;

    while ((s_tail != s_head) && (budget-- > 0U))
    {
        uint8_t byte = s_ring[s_tail];
        s_tail = (uint16_t)((s_tail + 1U) & RING_MASK);

        Protocol_FeedByte(byte);   /* 喂给原有帧解析状态机 */
    }
}

/* 返回 0 = 成功取到一个字节；返回 -1 = 环是空的，没数据 */
int BSP_UART_ReadByte(uint8_t *byte)
{
    if (byte == NULL) return -1;
    if (s_head == s_tail) return -1;   /* 读写指针相等 = 空 */

    *byte = s_ring[s_tail];             /* 取 tail 位置那个字节 */
    s_tail = (s_tail + 1U) & RING_MASK;  /* tail 前移 */
    return 0;
}

uint16_t BSP_UART_GetRxOverflow(void)
{
    return s_overflow;
}

/* ==================== 格式化输出 ==================== */
int BSP_UART_Printf(const char *fmt, ...)
{
    if (fmt == NULL) return -1;

    char tmp[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);

    if (n < 0) return -1;

    uint16_t len = (n < (int)sizeof(tmp)) ? (uint16_t)n : (uint16_t)(sizeof(tmp) - 1u);
    if (len == 0u) return 0;

    HAL_UART_Transmit(&huart1, (uint8_t *)tmp, len, 100);
    return (int)len;
}

/* ==================== 临时测试函数 ==================== */
void BSP_PWM_PulseTest_Demo(void)
{
    /* 测试点：0°, 45°, 90°, 135°, 180° */
    const float test_angles[] = {0.0f, 45.0f, 90.0f, 135.0f, 180.0f};
    /* 理论脉宽（按 500~2500 线性映射，每度 11.111μs） */
    const uint16_t theory_pulse[] = {
        500,  1000,  1500,  2000,  2500
    };
    char buf[80];

    int n = snprintf(buf, sizeof(buf), "\r\n==== T1 Angle->Pulse Test ====\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t *)buf, n, 100);

    for (uint8_t ch = 0; ch < 4; ch++)
    {
        snprintf(buf, sizeof(buf), "-- CH%d (zero=%u, dir=%d) --\r\n",
                 ch, SERVO_CALIB[ch].zero_pulse_us, SERVO_CALIB[ch].dir);
        HAL_UART_Transmit(&huart1, (uint8_t *)buf, strlen(buf), 100);

        for (uint8_t i = 0; i < 5; i++)
        {
            /* 1. 用你的真实函数算脉宽（带idx版本） */
            uint16_t pulse = BSP_PWM_AngleToPulse(ch, test_angles[i]);

            /* 2. 把舵机也真的转过去（可选，用于目视观察） */
           BSP_PWM_AngleToPulse(ch, test_angles[i]);

            /* 3. 打印 "角度 → 算出脉宽 → 理论脉宽 → 误差" */
            snprintf(buf, sizeof(buf),
                     "  %3.0f° -> %4u us (theory %4u us) %s\r\n",
                     test_angles[i], pulse, theory_pulse[i],
                     (abs((int)pulse - (int)theory_pulse[i]) <= 20) ? "OK" : "FAIL");
            HAL_UART_Transmit(&huart1, (uint8_t *)buf, strlen(buf), 100);

            HAL_Delay(200);   /* 每个点停 200ms，方便目视舵机位置 */
        }
    }

    n = snprintf(buf, sizeof(buf), "==== Test done ====\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t *)buf, n, 100);

    /* 测完归中 */
    float mid[4] = {90.0f, 90.0f, 90.0f, 90.0f};
    BSP_PWM_SetAllAngles(mid);
}
