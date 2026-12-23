//
// Created by HYX on 2026/12/13.
//

#ifndef PROJECT1_BSP_MOTOR_H
#define PROJECT1_BSP_MOTOR_H

#include <stdint.h>
typedef struct
{
    uint32_t base_id;
    uint32_t master_id;
    float pos_min, pos_max;
    float vel_min, vel_max;
    float tau_min, tau_max;
    float kp_min, kp_max;
    float kd_min, kd_max;

    float pos_des;
    float vel_des;
    float tau_des;
    float kp;
    float kd;

    float pos;
    float vel;
    float tau;
    float t_mos;
    float t_rotor;
    uint8_t err;
} Motor;

void Motor_Init(Motor *m, uint32_t base_id, uint32_t master_id,float pmin, float pmax,float vmin, float vmax,float tmin, float tmax,float kpmin, float kpmax,float kdmin, float kdmax);
void Motor_SetMITTarget(Motor *m, float pos, float vel, float tau,float kp, float kd);
void Motor_Enable(Motor *m);
void Motor_Disable(Motor *m);
void Motor_StoreZero(Motor *m);
void Motor_ClearError(Motor *m);
void Motor_RxCallback(uint32_t id, const uint8_t *data, uint8_t len);
float Motor_GetPos(const Motor *m);
float Motor_GetVel(const Motor *m);
float Motor_GetTau(const Motor *m);
float Motor_GetMosTemp(const Motor *m);
float Motor_GetRotorTemp(const Motor *m);
uint8_t Motor_GetErr(const Motor *m);

#endif //PROJECT1_BSP_MOTOR_H
