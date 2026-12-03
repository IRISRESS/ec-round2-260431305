#ifndef BSP_SERVO_H
#define BSP_SERVO_H

#include <stdint.h>
#include "stm32f1xx_hal_tim.h"
/* 注：htim3 的 extern 由 tim.h 提供，此处不重复声明 */

/* 舵机通道编号（SERVO_CNT 单独用宏，不混进枚举，避免当通道误用） */
typedef enum
{
    SERVO_CH1,
    SERVO_CH2,
    SERVO_CH3,
    SERVO_CH4,
} SERVO_ID;

#define SERVO_CNT   4U


extern uint16_t min_pulse[SERVO_CNT];
extern uint16_t max_pulse[SERVO_CNT];

void     BSP_Servo_InitAll(void);
void     BSP_Servo_SetPulse(SERVO_ID id, uint16_t us);

/* 纯计算：角度 → 脉宽（不输出），单位 us */
uint16_t BSP_Angle_To_Pulse(SERVO_ID id, float ang);

/* 设置角度并输出到 PWM */
void     BSP_Servo_SetAngle(SERVO_ID id, float ang);

#endif /* BSP_SERVO_H */
