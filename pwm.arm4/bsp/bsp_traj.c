#include "stm32f1xx_hal.h"   
#include "bsp_traj.h"
#include "bsp_servo.h"
#include <math.h>
#include <stdbool.h>
#define AXIS_CNT    4
#define DT          0.004f    /* 4ms → 250Hz，必须与 TIM4 周期一致 */
#define VEL_MAX     100.0f    /* °/s */
#define ACC_MAX     160.0f    /* °/s² */

static Joint_F_t   traj_start;
static Joint_F_t   traj_target;
static Joint_F_t   traj_out;
static Traj_State_t traj_sta;
static float       total_time;
static float       past;

/* ============ 单轴梯形规划（固定形态，T 由外部按同步缩放传入） ============ */
/* s:起点 e:终点 t:当前时刻 T:该轴规划总时长（与全局统一）            */
/* 返回：当前位置。要求 T 必须 >= 该轴理论最短时间，否则按最短时间处理 */
static float Traj_Trap_Sync(float s, float e, float T, float t)
{
    float disp = e - s;
    float d    = fabsf(disp);
    if (d < 1e-4f) return e;

    if (t <= 0.0f)    return s;
    if (t >= T)       return e;

    float amax = ACC_MAX;
    float vmax = VEL_MAX;

    /* 理论最短时间：梯形 or 三角，取实际形状 */
    float t_acc_min = vmax / amax;
    float s_acc_min = 0.5f * amax * t_acc_min * t_acc_min;
    bool  trapezoid = (2.0f * s_acc_min < d);

    float t_min;
    if (trapezoid)
    {
        float s_const = d - 2.0f * s_acc_min;
        float t_const = s_const / vmax;
        t_min = 2.0f * t_acc_min + t_const;
    }
    else
    {
        t_min = 2.0f * sqrtf(d / amax);   /* t_mid*2 */
    }

    /* 若外部给的 T 比理论最短还短，退化到最短时间（避免曲线错乱） */
    if (T < t_min) T = t_min;

    /* 时间缩放因子 —— 保持形状，等比例拉长/压缩加速度和速度 */
    float k = t_min / T;   /* <1 表示被拉长 */

    /* 用缩放后的等效 amax/vmax 重新规划 */
    /* 拉长时间 ⇒ 加速度按 k² 缩小，因为 a' = a*k²，T'=T/k 时位移一致 */
    float a = amax * k * k;
    float v = vmax * k;

    float ta = v / a;            /* 缩放后的加速段时长 */
    float sa = 0.5f * a * ta * ta;

    float pos;
    if (2.0f * sa >= d)
    {
        /* 三角型（缩放过） */
        float tm = sqrtf(d / a);
        if (t < tm)  pos = 0.5f * a * t * t;
        else         { float tt = T - t; pos = d - 0.5f * a * tt * tt; }
    }
    else
    {
        float s_const = d - 2.0f * sa;
        float tc      = s_const / v;
        float t1      = ta;
        float t2      = ta + tc;

        if      (t <= t1) pos = 0.5f * a * t * t;
        else if (t <= t2) pos = sa + v * (t - t1);
        else              { float tt = T - t; pos = d - 0.5f * a * tt * tt; }
    }

    if (disp < 0) pos = -pos;
    return s + pos;
}

/* ============ 计算单轴理论最短时间 ============ */
static float Axis_MinTime(float s, float e)
{
    float d = fabsf(e - s);
    if (d < 1e-4f) return 0.0f;

    float t_acc_min = VEL_MAX / ACC_MAX;
    float s_acc_min = 0.5f * ACC_MAX * t_acc_min * t_acc_min;

    if (2.0f * s_acc_min < d)
    {
        float s_const = d - 2.0f * s_acc_min;
        return 2.0f * t_acc_min + s_const / VEL_MAX;
    }
    else
    {
        return 2.0f * sqrtf(d / ACC_MAX);
    }
}

void Traj_Init(void)
{
    traj_sta = TRAJ_IDLE;
    past = 0.0f;
}

void Traj_Start(Joint_F_t start, Joint_F_t target)
{
    traj_start  = start;
    traj_target = target;
    past        = 0.0f;

    float t0 = Axis_MinTime(start.j0, target.j0);
    float t1 = Axis_MinTime(start.j1, target.j1);
    float t2 = Axis_MinTime(start.j2, target.j2);
    float t3 = Axis_MinTime(start.j3, target.j3);

    total_time = t0;
    if (t1 > total_time) total_time = t1;
    if (t2 > total_time) total_time = t2;
    if (t3 > total_time) total_time = t3;

    if (total_time < 0.02f) total_time = 0.02f;   /* 防瞬跳 */

    traj_sta = TRAJ_RUNNING;
}

/* TIM4 每 4ms 调一次 */
void Traj_Step(void)
{
    if (traj_sta != TRAJ_RUNNING) return;

    if (past >= total_time)
    {
        traj_out = traj_target;
        traj_sta = TRAJ_DONE;
        past = total_time;
    }
    else
    {
        traj_out.j0 = Traj_Trap_Sync(traj_start.j0, traj_target.j0, total_time, past);
        traj_out.j1 = Traj_Trap_Sync(traj_start.j1, traj_target.j1, total_time, past);
        traj_out.j2 = Traj_Trap_Sync(traj_start.j2, traj_target.j2, total_time, past);
        traj_out.j3 = Traj_Trap_Sync(traj_start.j3, traj_target.j3, total_time, past);
        past += DT;
    }

    BSP_Servo_SetAngle(SERVO_CH1, traj_out.j0);
    BSP_Servo_SetAngle(SERVO_CH2, traj_out.j1);
    BSP_Servo_SetAngle(SERVO_CH3, traj_out.j2);
    BSP_Servo_SetAngle(SERVO_CH4, traj_out.j3);
}

Traj_State_t Traj_GetState(void)
{
    return traj_sta;
}
