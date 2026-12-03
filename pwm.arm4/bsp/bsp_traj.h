#ifndef BSP_TRAJ_H
#define BSP_TRAJ_H

#include <stdint.h>

typedef struct
{
    float j0;
    float j1;
    float j2;
    float j3;
} Joint_F_t;

typedef enum
{
    TRAJ_IDLE,
    TRAJ_RUNNING,
    TRAJ_DONE
} Traj_State_t;

void Traj_Init(void);
void Traj_Start(Joint_F_t start, Joint_F_t target);
void Traj_Step(void);
Traj_State_t Traj_GetState(void);

#endif