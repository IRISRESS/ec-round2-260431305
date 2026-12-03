#ifndef BSP_PWM_H
#define BSP_PWM_H

#include <stdint.h>

/* ==================== 可调参数（集中在宏里，不散落） ==================== */
/* TIM3 时基：72MHz/(71+1)=1MHz -> 1tick = 1us */
#define PWM_TIM_PSC            71U
#define PWM_TIM_ARR            19999U          /* 20000us = 50Hz */
#define PWM_PERIOD_US          20000U

/* SG90 标称脉宽 */
#define PWM_PULSE_MIN_US       500U            /* 0度对应脉宽（按标定改） */
#define PWM_PULSE_MAX_US       2500U           /* 180度对应脉宽（按标定改） */
#define PWM_PULSE_MID_US       1500U

/* 角度与脉宽映射范围 */
#define ANGLE_MIN_DEG          0.0f
#define ANGLE_MAX_DEG          180.0f

/* 4 个关节编号 */
typedef enum {
    JOINT_BASE   = 0,   /* 底座旋转 TIM3_CH1 */
    JOINT_SHOULDER,     /* 肩       TIM3_CH2 */
    JOINT_ELBOW,        /* 肘       TIM3_CH3 */
    JOINT_GRIPPER,      /* 夹爪     TIM3_CH4 */
    JOINT_COUNT
} joint_id_t;

/* ==================== 接口 ==================== */
void    BSP_PWM_Init(void);
void    BSP_PWM_Start(void);
void    BSP_PWM_SetPulseUs(uint8_t ch, uint16_t pulse_us);   /* ch: 0~3 */
void    BSP_PWM_SetAngle(uint8_t ch, float angle_deg);
uint16_t BSP_PWM_AngleToPulse(float angle_deg);
float    BSP_PWM_PulseToAngle(uint16_t pulse_us);
/* 机械臂整体控制 */
void    BSP_PWM_SetAllAngles(const float angles[JOINT_COUNT]);
void    BSP_PWM_GetAllAngles(float angles[JOINT_COUNT]);

#endif /* BSP_PWM_H */
