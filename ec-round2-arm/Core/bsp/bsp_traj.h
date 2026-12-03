#ifndef BSP_TRAJ_H
#define BSP_TRAJ_H

#include <stdint.h>
#include "bsp_pwm.h"

#define TRAJ_JOINT_NUM            JOINT_COUNT

    /* 插补周期：4ms = 250Hz（满足"不低于200Hz"要求） */
#define TRAJ_PERIOD_MS            4U

/* 默认速度/加速度（度/秒、度/秒²），按机械臂实际标定后的能力改 */
#define TRAJ_MAX_VEL_DEG_PER_S    300.0f
#define TRAJ_MAX_ACC_DEG_PER_S2   1200.0f

typedef enum {
    TRAJ_IDLE = 0,
    TRAJ_RUNNING,
    TRAJ_DONE
} traj_state_t;

/* 单个轴的运动参数 */
typedef struct {
    float start;       /* 起点角度 */
    float target;      /* 目标角度 */
    float current;     /* 当前角度（每周期更新） */
    float distance;    /* 总行程（带符号） */
    float duration;    /* 单轴运动总时长（秒） */
    float max_vel;     /* 本轴使用的最大速度 */
    float max_acc;     /* 本轴使用的最大加速度 */
} traj_axis_t;

/* 规划器整体状态 */
typedef struct {
    traj_state_t state;
    traj_axis_t  axis[TRAJ_JOINT_NUM];
    float        t_elapsed;      /* 已运行时间（秒） */
    float        t_total;        /* 整体运动时长（秒，取各轴最大值，保证同起同停） */
} traj_ctx_t;

void  BSP_Traj_Init(void);

/* 启动一次多轴联动：targets[4] 为目标角度，duration_ms 为目标时长（0=按最大速度） */
void  BSP_Traj_Start(const float targets[TRAJ_JOINT_NUM], uint16_t duration_ms);

/* 每 4ms 调用一次（放在 4ms 定时中断或主循环 4ms 节拍里） */
void  BSP_Traj_Task4ms(void);

traj_state_t BSP_Traj_GetState(void);

/* 用于上报：获取当前各轴角度、当前目标 */
void  BSP_Traj_GetCurrent(float out[JOINT_COUNT]);

#endif /* BSP_TRAJ_H */
