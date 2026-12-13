#include"bsp_motor.h"
#include "bsp_can.h"

static uint16_t float_to_uint(float x, float x_min, float x_max, int bits)
{
    float span = x_max - x_min;
    uint32_t max_code = (1u << bits) - 1u;

    if (x < x_min) x = x_min;
    if (x > x_max) x = x_max;

    return (uint16_t)(((x - x_min) * max_code) / span);
}

static float uint_to_float(int x_int, float x_min, float x_max, int bits)
{
    float span = x_max - x_min;
    uint32_t max_code = (1u << bits) - 1u;
    return ((float)x_int * span / max_code) + x_min;
}

static int16_t sign_extend_16(uint16_t v)
{
    return (v & 0x8000) ? (int16_t)(v | 0xF000) : (int16_t)v;
}

static int16_t sign_extend_12(uint16_t v)
{
    return (v & 0x0800) ? (int16_t)(v | 0xF000) : (int16_t)v;
}

#define MOTOR_MAX_NUM  4
static Motor *motor_table[MOTOR_MAX_NUM] = {0};

static Motor *find_motor(uint32_t id)
{
    uint8_t i;
    for (i = 0; i < MOTOR_MAX_NUM; i++)
        if (motor_table[i] && motor_table[i]->base_id == id)
            return motor_table[i];
    return 0;
}

static uint32_t tx_id_of(const Motor *m)
{
    return m->base_id + 0x000;
}


void Motor_Init(Motor *m, uint32_t base_id,float pmin, float pmax,float vmin, float vmax,float tmin, float tmax,float kpmin, float kpmax,float kdmin, float kdmax)
{
    uint8_t i;
    m->pos_min  = pmin;  m->pos_max = pmax;
    m->vel_min  = vmin;  m->vel_max = vmax;
    m->tau_min  = tmin;  m->tau_max = tmax;
    m->kp_min   = kpmin; m->kp_max  = kpmax;
    m->kd_min   = kdmin; m->kd_max  = kdmax;
    m->base_id  = base_id;
    m->pos_des = 0; m->vel_des = 0; m->tau_des = 0;
    m->kp = 0;      m->kd = 0;
    m->pos = 0;     m->vel = 0;     m->tau = 0;
    m->t_mos = 0;   m->t_rotor = 0; m->err = 0;

    for (i = 0; i < MOTOR_MAX_NUM; i++)
    {
        if (motor_table[i] == 0)
        {
            motor_table[i] = m;
            BSP_CAN_RegisterRxCallback(base_id, Motor_RxCallback);
            break;
        }
    }
}

void Motor_SetMITTarget(Motor *m, float pos, float vel, float tau,float kp, float kd)
{
    uint8_t tx[8];
    m->pos_des = pos;  m->vel_des = vel;  m->tau_des = tau;
    m->kp = kp;        m->kd = kd;

    uint16_t p_code  = float_to_uint(pos,  m->pos_min, m->pos_max,  16);
    uint16_t v_code  = float_to_uint(vel, m->vel_min, m->vel_max,  12);
    uint16_t t_code  = float_to_uint(tau, m->tau_min, m->tau_max, 12);
    uint16_t kp_code = float_to_uint(kp,   m->kp_min,  m->kp_max,   12);
    uint16_t kd_code = float_to_uint(kd,   m->kd_min,  m->kd_max,   12);

    tx[0] = (p_code >> 8) & 0xFF;
    tx[1] =  p_code & 0xFF;
    tx[2] = (v_code >> 4) & 0xFF;
    tx[3] = (v_code & 0x0F) | (((kp_code >> 8) & 0x0F) << 4);
    tx[4] =  kp_code & 0xFF;
    tx[5] = (kd_code >> 4) & 0xFF;
    tx[6] = (kd_code & 0x0F) | (((t_code >> 8) & 0x0F) << 4);
    tx[7] =  t_code & 0xFF;

    BSP_CAN_Send(tx_id_of(m), tx, 8);
}

static void motor_send_cmd(Motor *m, uint8_t last_byte)
{
    uint8_t tx[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, last_byte};
    BSP_CAN_Send(tx_id_of(m), tx, 8);
}

void Motor_Enable(Motor *m)      { motor_send_cmd(m, 0xFC); }
void Motor_Disable(Motor *m)     { motor_send_cmd(m, 0xFD); }
void Motor_StoreZero(Motor *m)   { motor_send_cmd(m, 0xFE); }
void Motor_ClearError(Motor *m)   { motor_send_cmd(m, 0xFB); }

void Motor_RxCallback(uint32_t id, const uint8_t *data, uint8_t len)
{
    Motor *m = find_motor(id);
    uint16_t p_code, v_code, t_code;
    int16_t p_signed, v_signed, t_signed;

    if (!m || len < 8) return;
    m->err = data[0] >> 4;

    p_code = ((uint16_t)data[1] << 8) | data[2];
    v_code = ((uint16_t)data[3] << 4) | (data[4] & 0x0F);
    t_code = (((uint16_t)data[4] & 0xF0) << 4) | data[5];

    p_signed = sign_extend_16(p_code);
    v_signed = sign_extend_12(v_code);
    t_signed = sign_extend_12(t_code);

    m->pos     = uint_to_float(p_signed, m->pos_min, m->pos_max,  16);
    m->vel     = uint_to_float(v_signed, m->vel_min, m->vel_max, 12);
    m->tau     = uint_to_float(t_signed, m->tau_min, m->tau_max, 12);
    m->t_mos   = (float)data[6];
    m->t_rotor = (float)data[7];
}

float   Motor_GetPos(const Motor *m)       { return m->pos; }
float   Motor_GetVel(const Motor *m)       { return m->vel; }
float   Motor_GetTau(const Motor *m)       { return m->tau; }
float   Motor_GetMosTemp(const Motor *m)   { return m->t_mos; }
float   Motor_GetRotorTemp(const Motor *m) { return m->t_rotor; }
uint8_t Motor_GetErr(const Motor *m)       { return m->err; }