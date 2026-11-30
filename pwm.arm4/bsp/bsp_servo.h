#ifndef BSP_SERVO_H
#define BSP_SERVO_H

#include "main.h"
#include "stm32f1xx_hal_tim.h"

typedef enum
{
    SERVO_CH1,
    SERVO_CH2,
    SERVO_CH3,
    SERVO_CH4,
    SERVO_CNT,
} SERVO_ID;
extern TIM_HandleTypeDef htim3;
void BSP_Servo_InitAll(void);
void BSP_Servo_SetPulse(SERVO_ID id,uint16_t us);
uint16_t BSP_Servo_GetMinPulse(SERVO_ID id);
uint16_t BSP_Servo_GetMaxPulse(SERVO_ID id);

#endif