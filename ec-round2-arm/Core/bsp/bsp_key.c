/* bsp_key.c */
#include "bsp_key.h"
#include "main.h"

#define KEY_DEBOUNCE_MS   20U
#define KEY_ACTIVE_LEVEL  GPIO_PIN_RESET   /* 按下为低，按你的板子改 */

static uint8_t  s_last_raw    = 0;
static uint32_t s_last_change = 0;
static uint8_t  s_stable      = 0;

void BSP_KEY_Init(void)
{
    s_last_raw = (HAL_GPIO_ReadPin(KEY_1_GPIO_Port, KEY_1_Pin) == KEY_ACTIVE_LEVEL);
    s_stable   = s_last_raw;
}

uint8_t BSP_KEY_IsPressed(void)
{
    return (HAL_GPIO_ReadPin(KEY_1_GPIO_Port, KEY_1_Pin) == KEY_ACTIVE_LEVEL) ? 1U : 0U;
}

/* 需要每 1ms 或几 ms 在循环里调用一次（T0 用主循环轮询即可） */
uint8_t BSP_KEY_ScanEvent(void)
{
    uint8_t raw = BSP_KEY_IsPressed();
    uint32_t now = HAL_GetTick();

    if (raw != s_last_raw)
    {
        s_last_raw    = raw;
        s_last_change = now;
    }
    else if ((now - s_last_change) >= KEY_DEBOUNCE_MS)
    {
        if (raw != s_stable)
        {
            s_stable = raw;
            if (s_stable) return 1U;   /* 下降沿→按下事件 */
        }
    }
    return 0U;
}
