/* bsp_selfcheck.c */
#include "bsp_selfcheck.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "main.h"
#include <stdio.h>
#include <string.h>
#include "usart.h"

/* ---------------- 工程宏：写在配置文件/宏里，不散落 ---------------- */
#define APP_NAME        "pwm_arm4"
#define APP_VERSION     "1.0.0"

/* ---------------- 内部状态 ---------------- */
static uint32_t s_tick_1ms    = 0;
static uint32_t s_led_counter = 0;
static uint8_t  s_boot_msg_done = 0;

/* ---------------- 复位原因字符串 ---------------- */
static const char *GetResetReason(void)
{
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST))  return "POR/PDR";
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST))  return "Software";
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)) return "IWDG";
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST)) return "WWDG";
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_LPWRRST)) return "Low-Power";
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST))  return "External Pin";
    return "Unknown";
}

/* ---------------- 初始化：清复位标志，准备就绪 ---------------- */
void App_SelfTest_Init(void)
{
    BSP_LED_Init();
    BSP_KEY_Init();
    s_tick_1ms    = 0;
    s_led_counter = 0;
    s_boot_msg_done = 0;
    /* 让 LED 初始灭 */
    BSP_LED_Off();
}

/* ---------------- 1ms 节拍任务：LED 1Hz 翻转 ---------------- */
void App_SelfTest_Task1ms(void)
{
    s_tick_1ms++;

    /* LED 1Hz：每 500ms 翻转一次，周期 1s */
    s_led_counter++;
    if (s_led_counter >= 500U)
    {
        s_led_counter = 0;
        BSP_LED_Toggle();
    }
}

/* ---------------- 主循环任务：开机打印一次 + 按键翻转LED ---------------- */
void App_SelfTest_Loop(void)
{
    /* 开机自检信息只打印一次 */
    if (!s_boot_msg_done)
    {
        s_boot_msg_done = 1;

        char buf[128];
        int n = snprintf(buf, sizeof(buf),
            "\r\n==== %s v%s boot ====\r\n"
            "MCU     : STM32F103\r\n"
            "SYSCLK  : %lu Hz\r\n"
            "HCLK    : %lu Hz\r\n"
            "PCLK1   : %lu Hz\r\n"
            "PCLK2   : %lu Hz\r\n"
            "Reset   : %s\r\n"
            "===========================\r\n",
            APP_NAME, APP_VERSION,
            (unsigned long)HAL_RCC_GetSysClockFreq(),
            (unsigned long)HAL_RCC_GetHCLKFreq(),
            (unsigned long)HAL_RCC_GetPCLK1Freq(),
            (unsigned long)HAL_RCC_GetPCLK2Freq(),
            GetResetReason());

        HAL_UART_Transmit(&huart1, (uint8_t *)buf, (uint16_t)n, 100);

        /* 清除复位标志，便于下次判断 */
        __HAL_RCC_CLEAR_RESET_FLAGS();
    }

    /* 按键：反转 LED 状态（消抖事件） */
    if (BSP_KEY_ScanEvent())
    {
        BSP_LED_Toggle();
        const char *msg = "[KEY] pressed\r\n";
        HAL_UART_Transmit(&huart1, (const uint8_t *)msg, strlen(msg), 100);
    }
}
