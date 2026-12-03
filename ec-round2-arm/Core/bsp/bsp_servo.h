#ifndef BSP_SERVO_H
#define BSP_SERVO_H

#include <stdint.h>

/* 函数原型 */
void     BSP_Servo_Init(void);
void     BSP_Servo_SetAngle(uint8_t id, float angle_deg);
float    BSP_Servo_GetAngle(uint8_t id);

/* 4 个关节编号 */
typedef enum {
    JOINT_BASE   = 0,
    JOINT_SHOULDER,
    JOINT_ELBOW,
    JOINT_GRIPPER,
    JOINT_COUNT          /* = 4 */
} joint_id_t;
void     BSP_Servo_SetAllAngles(const float angles[JOINT_COUNT]);
/* 每通道标定表结构 */
typedef struct {
    uint16_t zero_pulse_us;   /* 90° 中位脉宽 */
    int8_t   dir;             /* +1 正转 / -1 反转 */
    float    min_angle_deg;   /* 软限位下界 */
    float    max_angle_deg;   /* 软限位上界 */
} servo_calib_t;

/* 标定表（定义在 bsp_servo.c） */
extern const servo_calib_t SERVO_CALIB[JOINT_COUNT];

#endif /* BSP_SERVO_H */
