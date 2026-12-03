
#include "bsp_pwm.h"
#include "tim.h"        /* CubeMX 生成，定义 htim3 */
#include <math.h>

/* 每轴实际角度值缓存（用于 Get） */
static float s_angle_deg[JOINT_COUNT] = {90.0f, 90.0f, 90.0f, 90.0f};

/* 角度转脉宽：线性映射 [ANGLE_MIN, ANGLE_MAX] -> [PULSE_MIN, PULSE_MAX] */
uint16_t BSP_PWM_AngleToPulse(float angle_deg)
{
    if (angle_deg < ANGLE_MIN_DEG) angle_deg = ANGLE_MIN_DEG;
    if (angle_deg > ANGLE_MAX_DEG) angle_deg = ANGLE_MAX_DEG;

    float pulse = (float)PWM_PULSE_MIN_US +
                  (angle_deg - ANGLE_MIN_DEG) *
                  (float)(PWM_PULSE_MAX_US - PWM_PULSE_MIN_US) /
                  (ANGLE_MAX_DEG - ANGLE_MIN_DEG);

    return (uint16_t)(pulse + 0.5f);
}

float BSP_PWM_PulseToAngle(uint16_t pulse_us)
{
    float angle = (float)(pulse_us - PWM_PULSE_MIN_US) *
                  (ANGLE_MAX_DEG - ANGLE_MIN_DEG) /
                  (float)(PWM_PULSE_MAX_US - PWM_PULSE_MIN_US) +
                  ANGLE_MIN_DEG;
    return angle;
}

void BSP_PWM_Init(void)
{
    /* 启动 TIM3 4 通道 PWM */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
    /* 初值置中位 */
    for (uint8_t i = 0; i < JOINT_COUNT; i++) {
        BSP_PWM_SetAngle(i, 90.0f);
    }
}

void BSP_PWM_Start(void)
{
    BSP_PWM_Init();
}

void BSP_PWM_SetPulseUs(uint8_t ch, uint16_t pulse_us)
{
    if (pulse_us < PWM_PULSE_MIN_US) pulse_us = PWM_PULSE_MIN_US;
    if (pulse_us > PWM_PULSE_MAX_US) pulse_us = PWM_PULSE_MAX_US;

    switch (ch) {
        case 0: __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse_us); break;
        case 1: __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, pulse_us); break;
        case 2: __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse_us); break;
        case 3: __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, pulse_us); break;
        default: break;
    }
}

void BSP_PWM_SetAngle(uint8_t ch, float angle_deg)
{
    if (ch >= JOINT_COUNT) return;
    uint16_t pulse = BSP_PWM_AngleToPulse(angle_deg);
    BSP_PWM_SetPulseUs(ch, pulse);
    s_angle_deg[ch] = BSP_PWM_PulseToAngle(pulse);
}

void BSP_PWM_SetAllAngles(const float angles[JOINT_COUNT])
{
    for (uint8_t i = 0; i < JOINT_COUNT; i++) {
        BSP_PWM_SetAngle(i, angles[i]);
    }
}

void BSP_PWM_GetAllAngles(float angles[JOINT_COUNT])
{
    for (uint8_t i = 0; i < JOINT_COUNT; i++) {
        angles[i] = s_angle_deg[i];
    }
}
