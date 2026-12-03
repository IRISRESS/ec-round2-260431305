#include "bsp_servo.h"
#include "tim.h"            /* htim3 的 extern 来源 */
#include "stm32f1xx_hal_tim.h"
#include <stdint.h>

/* ========================= 校准参数 ========================= */
/* 四路独立校准上下限（单位 us）
 * 说明：
 *   CH1 ~ CH4 的取值来自实测撞限位后回退，限定各通道物理安全范围。
 *   BSP_Servo_SetPulse 会按对应通道的 min/max 做硬限幅。
 */
uint16_t min_pulse[SERVO_CNT] = {500,  500,  500,  1150};
uint16_t max_pulse[SERVO_CNT] = {2500, 1900, 2000, 1500};

/* 通道映射：SERVO_ID → TIM3 比较通道 */
static const uint32_t ch_map[SERVO_CNT] =
{
    TIM_CHANNEL_1,
    TIM_CHANNEL_2,
    TIM_CHANNEL_3,
    TIM_CHANNEL_4,
};

/* ========================= 初始化 ========================= */
void BSP_Servo_InitAll(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

    /* 各通道按自身有效范围的中点归中 */
    for (int i = 0; i < (int)SERVO_CNT; i++)
    {
        uint16_t mid = (uint16_t)(((uint32_t)min_pulse[i] + max_pulse[i]) / 2U);
        BSP_Servo_SetPulse((SERVO_ID)i, mid);
    }
}

/* ========================= 脉宽输出 ========================= */
void BSP_Servo_SetPulse(SERVO_ID id, uint16_t us)
{
    if ((int)id < 0 || id >= SERVO_CNT) return;

    /* 按通道校准范围硬限幅，防止撞限位 */
    if (us < min_pulse[id]) us = min_pulse[id];
    if (us > max_pulse[id]) us = max_pulse[id];

    __HAL_TIM_SET_COMPARE(&htim3, ch_map[id], us);
}

/* ========================= 角度转换 ========================= */
uint16_t BSP_Angle_To_Pulse(SERVO_ID id, float ang)
{
    if ((int)id < 0 || id >= SERVO_CNT) return 0;

    /* 限制角度到 0~180° */
    if (ang < 0.0f)   ang = 0.0f;
    if (ang > 180.0f) ang = 180.0f;

    /* 按该通道有效脉宽范围映射 0~180°（纯计算，不输出） */
    float pulse_f = ang * ((float)max_pulse[id] - (float)min_pulse[id]) / 180.0f
                    + (float)min_pulse[id];

    return (uint16_t)(pulse_f + 0.5f);   /* +0.5 四舍五入，减少误差 */
}

/* ========================= 设置角度并输出 ========================= */
void BSP_Servo_SetAngle(SERVO_ID id, float ang)
{
    BSP_Servo_SetPulse(id, BSP_Angle_To_Pulse(id, ang));
}
