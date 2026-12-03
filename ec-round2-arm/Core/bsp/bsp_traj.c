#include "bsp_traj.h"
#include <math.h>

static traj_ctx_t s_ctx;

void BSP_Traj_Init(void)
{
    s_ctx.state = TRAJ_IDLE;
    s_ctx.t_elapsed = 0.0f;
    s_ctx.t_total = 0.0f;
    for (uint8_t i = 0; i < TRAJ_JOINT_NUM; i++) {
        s_ctx.axis[i].start = 90.0f;
        s_ctx.axis[i].target = 90.0f;
        s_ctx.axis[i].current = 90.0f;
        s_ctx.axis[i].distance = 0.0f;
        s_ctx.axis[i].duration = 0.0f;
        s_ctx.axis[i].max_vel = TRAJ_MAX_VEL_DEG_PER_S;
        s_ctx.axis[i].max_acc = TRAJ_MAX_ACC_DEG_PER_S2;
    }
}

/* 内部：计算一个双精度浮点的梯形时间 */
static float calc_trapezoid_time(float dist, float max_vel, float max_acc)
{
    float S = fabsf(dist);
    if (S < 1e-4f) return 0.0f;

    /* 加速到 max_vel 需要的距离 */
    float Sa = (max_vel * max_vel) / (2.0f * max_acc);
    float t;
    if (S >= 2.0f * Sa) {
        /* 完整梯形 */
        float Sc = S - 2.0f * Sa;
        t = 2.0f * (max_vel / max_acc) + Sc / max_vel;
    } else {
        /* 三角形：达不到 max_vel，实际峰值 Vp = sqrt(S*A) */
        float Vp = sqrtf(S * max_acc);
        t = 2.0f * Vp / max_acc;
    }
    return t;
}

/* 内部：按统一时长 T 重新计算单轴速度/加速度，使其在 T 内完成 */
static void scale_axis_to_duration(traj_axis_t *ax, float T)
{
    float S = fabsf(ax->distance);
    if (S < 1e-4f || T <= 1e-6f) {
        ax->duration = 0.0f;
        return;
    }

    /* 给定行程 S 和总时长 T，梯形（加速度=减速度）：
       若假设加速时间 ta，则 S = 2*(0.5*A*ta^2) + V*(T-2ta)，V = A*ta
       -> S = A*ta^2 + A*ta*(T-2ta) = A*ta*T - A*ta^2
       解 A 与 ta 的关系较复杂，简化方案：用均速 + 加减速系数。
       本实现采用 "等加速度占比" 近似：设加速时间 = 总时间 20%，
       则 Vmax 与 A 由 S, T 反解，保证位移与时长精确符合。 */

    float ta = 0.2f * T;                 /* 加减速各占 20% */
    /* 位移：S = A*ta*T - A*ta^2（梯形，加速=减速度） */
    float denom = (ta * T - ta * ta);
    float A;
    if (denom <= 1e-6f) {
        /* T 极短，退化为匀速 */
        A = 0.0f;
    } else {
        A = S / denom;
    }

    float V = A * ta;

    /* 限制在全局最大范围内 */
    if (V > TRAJ_MAX_VEL_DEG_PER_S) V = TRAJ_MAX_VEL_DEG_PER_S;
    if (A > TRAJ_MAX_ACC_DEG_PER_S2) A = TRAJ_MAX_ACC_DEG_PER_S2;

    ax->duration = T;
    ax->max_vel = V;
    ax->max_acc = A;
}

void BSP_Traj_Start(const float targets[TRAJ_JOINT_NUM], uint16_t duration_ms)
{
    float max_time = 0.0f;

    /* 1. 记录起点，算各轴行程与理想梯形时间 */
    for (uint8_t i = 0; i < TRAJ_JOINT_NUM; i++) {
        s_ctx.axis[i].start = s_ctx.axis[i].current;
        s_ctx.axis[i].target = targets[i];
        s_ctx.axis[i].distance = targets[i] - s_ctx.axis[i].start;
    }

    if (duration_ms == 0) {
        /* 按最大速度各自规划，取最长的时间作为整体 Tmax */
        for (uint8_t i = 0; i < TRAJ_JOINT_NUM; i++) {
            float t = calc_trapezoid_time(s_ctx.axis[i].distance,
                                          TRAJ_MAX_VEL_DEG_PER_S,
                                          TRAJ_MAX_ACC_DEG_PER_S2);
            if (t > max_time) max_time = t;
        }
    } else {
        max_time = (float)duration_ms / 1000.0f;
    }

    if (max_time < 1e-3f) max_time = 1e-3f;   /* 至少 1ms */


    /* 2. 各轴按统一时长 max_time 重算速度/加速度，保证同起同停 */
    for (uint8_t i = 0; i < TRAJ_JOINT_NUM; i++) {
        scale_axis_to_duration(&s_ctx.axis[i], max_time);
    }

    s_ctx.t_total = max_time;
    s_ctx.t_elapsed = 0.0f;
    s_ctx.state = TRAJ_RUNNING;
}

/* 内部：给定单轴梯形参数，求时刻 t 的位置 */
static float eval_trapezoid(const traj_axis_t *ax, float t)
{
    if (ax->duration <= 1e-6f) return ax->target;

    float T = ax->duration;
    float S = ax->distance;
    float dir = (S >= 0.0f) ? 1.0f : -1.0f;
    float absS = fabsf(S);

    float A = ax->max_acc;
    float V = ax->max_vel;

    float ta = V / A;                /* 加速段时长 */
    float Sa = 0.5f * A * ta * ta;    /* 加速段位移 */

    if (2.0f * Sa > absS) {
        /* 三角形 */
        float Vp = sqrtf(absS * A);
        ta = Vp / A;
        Sa = 0.5f * A * ta * ta;
    }

    float pos;
    if (t <= 0.0f) {
        pos = 0.0f;
    } else if (t < ta) {
        pos = 0.5f * A * t * t;
    } else if (t < T - ta) {
        pos = Sa + V * (t - ta);
        /* 若三角形，V 应为 Vp 而非原本 max_vel，需重算 */
        float Vuse = A * ta;
        pos = Sa + Vuse * (t - ta);
    } else if (t < T) {
        float td = T - t;
        pos = absS - 0.5f * A * td * td;
    } else {
        pos = absS;
    }

    return ax->start + dir * pos;
}

void BSP_Traj_Task4ms(void)
{
    if (s_ctx.state != TRAJ_RUNNING) return;

    s_ctx.t_elapsed += (float)TRAJ_PERIOD_MS / 1000.0f;

    if (s_ctx.t_elapsed >= s_ctx.t_total) {
        /* 到位 */
        for (uint8_t i = 0; i < TRAJ_JOINT_NUM; i++) {
            s_ctx.axis[i].current = s_ctx.axis[i].target;
        }
        s_ctx.state = TRAJ_DONE;
    } else {
        for (uint8_t i = 0; i < TRAJ_JOINT_NUM; i++) {
            s_ctx.axis[i].current = eval_trapezoid(&s_ctx.axis[i], s_ctx.t_elapsed);
        }
    }

    /* 输出到 PWM */
    float out[JOINT_COUNT];
    for (uint8_t i = 0; i < JOINT_COUNT; i++) out[i] = s_ctx.axis[i].current;
    BSP_PWM_SetAllAngles(out);
}

traj_state_t BSP_Traj_GetState(void) { return s_ctx.state; }

void BSP_Traj_GetCurrent(float out[JOINT_COUNT])
{
    for (uint8_t i = 0; i < JOINT_COUNT; i++) out[i] = s_ctx.axis[i].current;
}
