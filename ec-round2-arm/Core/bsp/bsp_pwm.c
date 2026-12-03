
#include "bsp_pwm.h"
#include "tim.h"        /* CubeMX 生成，定义 htim3 */
#include <math.h>
#include "bsp_servo.h"
const servo_calib_t SERVO_CALIB[JOINT_COUNT] = {
    /* zero_pulse_us, dir, min_angle_deg, max_angle_deg */
    { 1500U, +1,  0.0f, 180.0f },   /* JOINT_BASE */
    { 1500U, +1, 0.0f, 126.0f },   /* JOINT_SHOULDER */
    { 1500U, +1,  0.0f, 135.0f },   /* JOINT_ELBOW */
    { 1500U, +1,  58.5f, 90.0f },   /* JOINT_GRIPPER */
};
/* 每轴实际角度值缓存（用于 Get） */
static float s_angle_deg[JOINT_COUNT] = {90.0f, 90.0f, 90.0f, 90.0f};
 uint16_t BSP_PWM_AngleToPulse(uint8_t ch, float angle_deg);   /* 内部函数声明 */
/* 角度转脉宽：线性映射 [ANGLE_MIN, ANGLE_MAX] -> [PULSE_MIN, PULSE_MAX] */
/*uint16_t BSP_PWM_AngleToPulse(float angle_deg)
{
    if (angle_deg < ANGLE_MIN_DEG) angle_deg = ANGLE_MIN_DEG;
    if (angle_deg > ANGLE_MAX_DEG) angle_deg = ANGLE_MAX_DEG;

    float pulse = (float)PWM_PULSE_MIN_US +
                  (angle_deg - ANGLE_MIN_DEG) *
                  (float)(PWM_PULSE_MAX_US - PWM_PULSE_MIN_US) /
                  (ANGLE_MAX_DEG - ANGLE_MIN_DEG);

    return (uint16_t)(pulse + 0.5f);
}
*/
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
    float mid[JOINT_COUNT] = {90.0f, 90.0f, 90.0f, 90.0f};
    BSP_PWM_SetAllAngles(mid);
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
    uint16_t pulse = BSP_PWM_AngleToPulse(ch,angle_deg);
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

uint16_t BSP_PWM_AngleToPulse(uint8_t ch, float angle_deg)
{if (ch >= JOINT_COUNT) ch = JOINT_COUNT - 1;

    const servo_calib_t *c = &SERVO_CALIB[ch];

    /* 1. 用本通道自己的安全限位钳位 */
    if (angle_deg < c->min_angle_deg) angle_deg = c->min_angle_deg;
    if (angle_deg > c->max_angle_deg) angle_deg = c->max_angle_deg;

    float pulse=(float)c->zero_pulse_us+(float)c->dir*(angle_deg-90.0f)*(2000.0f/180.0f);
    if(pulse<(float)PWM_PULSE_MIN_US) pulse=(float)PWM_PULSE_MIN_US;
    if(pulse>(float)PWM_PULSE_MAX_US) pulse=(float)PWM_PULSE_MAX_US;
    return (uint16_t)(pulse+0.5f);
    /* 2. 用本通道的限位换算脉宽（0°→MIN, 180°→MAX，不含 zero 偏移时）*/
    //float ratio = (angle_deg - c->min_angle_deg) /
   //               (c->max_angle_deg - c->min_angle_deg);

  //  uint16_t pulse = (uint16_t)((float)PWM_PULSE_MIN_US +
                               // ratio * (float)(PWM_PULSE_MAX_US - PWM_PULSE_MIN_US) + 0.5f);

    /* 3. 应用方向 */
   // if (c->dir < 0) {
   //     pulse = (uint16_t)(PWM_PULSE_MIN_US + PWM_PULSE_MAX_US - pulse);}
   // if (ch >= JOINT_COUNT) return PWM_PULSE_MID_US;
    /* 钳位到软限位 */
    //if (angle_deg < SERVO_CALIB[ch].min_angle_deg) angle_deg = SERVO_CALIB[ch].min_angle_deg;
    //if (angle_deg > SERVO_CALIB[ch].max_angle_deg) angle_deg = SERVO_CALIB[ch].max_angle_deg;
    /* 以 90° 为零位，每度 11.111us（=2000us/180°），按 dir 决定正反 */
   // float delta_us = (angle_deg - 90.0f) * (2000.0f / 180.0f) * SERVO_CALIB[ch].dir;
    //int32_t pulse = (int32_t)SERVO_CALIB[ch].zero_pulse_us + (int32_t)delta_us;
    /* 硬钳位到物理范围 */
    //if (pulse < (int32_t)PWM_PULSE_MIN_US) pulse = PWM_PULSE_MIN_US;
   // if (pulse > (int32_t)PWM_PULSE_MAX_US) pulse = PWM_PULSE_MAX_US;
    //return (uint16_t)pulse;
}
void BSP_Servo_SetAngleClamped(uint8_t ch, float angle_deg)
{
    BSP_PWM_SetPulseUs(ch, BSP_PWM_AngleToPulse(ch, angle_deg));
}
