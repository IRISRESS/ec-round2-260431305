#include "bsp_servo.h"

// 四路独立校准上下限
static uint16_t min_pulse[SERVO_CNT] = {500, 500, 1150, 500};
static uint16_t max_pulse[SERVO_CNT] = {2500, 1750, 1500, 2500};

// 通道映射
static uint32_t ch_map[SERVO_CNT] =
{
    TIM_CHANNEL_1,
    TIM_CHANNEL_2,
    TIM_CHANNEL_3,
    TIM_CHANNEL_4
};

// 启动所有通道 PWM
void BSP_Servo_InitAll(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

    // 全部归中 1500 us
    for(int i = 0; i < SERVO_CNT; i++)
    {
        BSP_Servo_SetPulse((SERVO_ID)i, 1500);
                          
    }
}

// 设置脉冲，单位 us
void BSP_Servo_SetPulse(SERVO_ID id, uint16_t us)
{
    if(id >= SERVO_CNT) return;

    // 硬保护边界
    if(us < 500) us = 500;
    if(us > 2500) us = 2500;

    __HAL_TIM_SET_COMPARE(&htim3, ch_map[id], us);
}

uint16_t BSP_Servo_GetMinPulse(SERVO_ID id)
{
    if(id >= SERVO_CNT) return 0;
    return min_pulse[id];
}

uint16_t BSP_Servo_GetMaxPulse(SERVO_ID id)
{
    if(id >= SERVO_CNT) return 0;
    return max_pulse[id];
}