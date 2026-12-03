#include "bsp_ins.h"

#include <math.h>
#include <string.h>

#define INS_KP                    1.0f
#define INS_KI                    0.05f
#define INS_INTEGRAL_LIMIT_DPS    2.0f
#define INS_DEG2RAD               0.017453292519943295f
#define INS_RAD2DEG               57.29577951308232f
#define INS_ACC_MIN_G             0.70f
#define INS_ACC_MAX_G             1.30f
#define INS_DT_MIN_S              0.0002f
#define INS_DT_MAX_S              0.0200f

static ins_data_t s_data;
static float s_bias_dps[3];
static float s_integral[3];
static uint64_t s_last_timestamp_us;
static uint8_t s_initialized;

static void ins_init_from_accel(const float accel_g[3])
{
    const float ax = accel_g[0];
    const float ay = accel_g[1];
    const float az = accel_g[2];
    const float norm = sqrtf(ax * ax + ay * ay + az * az);

    if ((norm < INS_ACC_MIN_G) || (norm > INS_ACC_MAX_G)) {
        s_data.q[0] = 1.0f;
        s_data.q[1] = 0.0f;
        s_data.q[2] = 0.0f;
        s_data.q[3] = 0.0f;
        return;
    }

    {
        const float roll = atan2f(ay, az);
        const float pitch = atan2f(-ax, sqrtf(ay * ay + az * az));
        const float cr = cosf(0.5f * roll);
        const float sr = sinf(0.5f * roll);
        const float cp = cosf(0.5f * pitch);
        const float sp = sinf(0.5f * pitch);

        s_data.q[0] = cr * cp;
        s_data.q[1] = sr * cp;
        s_data.q[2] = cr * sp;
        s_data.q[3] = -sr * sp;
    }
}

static void ins_quaternion_to_euler(void)
{
    const float w = s_data.q[0];
    const float x = s_data.q[1];
    const float y = s_data.q[2];
    const float z = s_data.q[3];
    float sin_pitch = 2.0f * (w * y - z * x);

    if (sin_pitch > 1.0f) {
        sin_pitch = 1.0f;
    } else if (sin_pitch < -1.0f) {
        sin_pitch = -1.0f;
    }

    s_data.roll_deg = atan2f(2.0f * (w * x + y * z),
                             1.0f - 2.0f * (x * x + y * y)) * INS_RAD2DEG;
    s_data.pitch_deg = asinf(sin_pitch) * INS_RAD2DEG;
    s_data.yaw_deg = atan2f(2.0f * (w * z + x * y),
                            1.0f - 2.0f * (y * y + z * z)) * INS_RAD2DEG;
}

static void ins_mahony_update(const float gyro_dps[3],
                              const float accel_g[3],
                              float dt_s)
{
    float q0 = s_data.q[0];
    float q1 = s_data.q[1];
    float q2 = s_data.q[2];
    float q3 = s_data.q[3];
    float gx = gyro_dps[0] * INS_DEG2RAD;
    float gy = gyro_dps[1] * INS_DEG2RAD;
    float gz = gyro_dps[2] * INS_DEG2RAD;
    float ax = accel_g[0];
    float ay = accel_g[1];
    float az = accel_g[2];
    const float acc_norm = sqrtf(ax * ax + ay * ay + az * az);

    if ((acc_norm > INS_ACC_MIN_G) && (acc_norm < INS_ACC_MAX_G)) {
        float vx;
        float vy;
        float vz;
        float ex;
        float ey;
        float ez;

        ax /= acc_norm;
        ay /= acc_norm;
        az /= acc_norm;

        vx = 2.0f * (q1 * q3 - q0 * q2);
        vy = 2.0f * (q0 * q1 + q2 * q3);
        vz = q0 * q0 - q1 * q1 - q2 * q2 + q3 * q3;

        ex = ay * vz - az * vy;
        ey = az * vx - ax * vz;
        ez = ax * vy - ay * vx;

        s_integral[0] += INS_KI * ex * dt_s;
        s_integral[1] += INS_KI * ey * dt_s;
        s_integral[2] += INS_KI * ez * dt_s;

        for (uint8_t i = 0U; i < 3U; i++) {
            const float limit = INS_INTEGRAL_LIMIT_DPS * INS_DEG2RAD;

            if (s_integral[i] > limit) {
                s_integral[i] = limit;
            } else if (s_integral[i] < -limit) {
                s_integral[i] = -limit;
            }
        }

        gx += INS_KP * ex + s_integral[0];
        gy += INS_KP * ey + s_integral[1];
        gz += INS_KP * ez + s_integral[2];
    }

    {
        const float half_dt = 0.5f * dt_s;
        const float q0_dot = -q1 * gx - q2 * gy - q3 * gz;
        const float q1_dot =  q0 * gx + q2 * gz - q3 * gy;
        const float q2_dot =  q0 * gy - q1 * gz + q3 * gx;
        const float q3_dot =  q0 * gz + q1 * gy - q2 * gx;
        float norm;

        q0 += q0_dot * half_dt;
        q1 += q1_dot * half_dt;
        q2 += q2_dot * half_dt;
        q3 += q3_dot * half_dt;

        norm = sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
        if (norm > 0.000001f) {
            s_data.q[0] = q0 / norm;
            s_data.q[1] = q1 / norm;
            s_data.q[2] = q2 / norm;
            s_data.q[3] = q3 / norm;
        }
    }
}

void ins_init(const imu_data_t *imu)
{
    if (imu == NULL) {
        return;
    }

    memset(&s_data, 0, sizeof(s_data));
    memset(s_bias_dps, 0, sizeof(s_bias_dps));
    memset(s_integral, 0, sizeof(s_integral));

    s_data.accel_g[0] = imu->acc_g[0];
    s_data.accel_g[1] = imu->acc_g[1];
    s_data.accel_g[2] = imu->acc_g[2];
    ins_init_from_accel(s_data.accel_g);
    ins_quaternion_to_euler();

    s_last_timestamp_us = 0U;
    s_initialized = 1U;
}

void ins_set_gyro_bias(const float bias_dps[3])
{
    if (bias_dps == NULL) {
        return;
    }

    s_bias_dps[0] = bias_dps[0];
    s_bias_dps[1] = bias_dps[1];
    s_bias_dps[2] = bias_dps[2];
}

void ins_update(const imu_data_t *imu, uint64_t timestamp_us)
{
    float dt_s;

    if ((imu == NULL) || (s_initialized == 0U)) {
        return;
    }

    if (s_last_timestamp_us == 0U) {
        s_last_timestamp_us = timestamp_us;
        dt_s = INS_DT_MIN_S;
    } else {
        dt_s = (float)(timestamp_us - s_last_timestamp_us) * 0.000001f;
        s_last_timestamp_us = timestamp_us;
    }

    if (dt_s < INS_DT_MIN_S) {
        dt_s = INS_DT_MIN_S;
    } else if (dt_s > INS_DT_MAX_S) {
        dt_s = INS_DT_MAX_S;
    }

    s_data.accel_g[0] = imu->acc_g[0];
    s_data.accel_g[1] = imu->acc_g[1];
    s_data.accel_g[2] = imu->acc_g[2];
    s_data.gyro_dps[0] = imu->gyro_dps[0] - s_bias_dps[0];
    s_data.gyro_dps[1] = imu->gyro_dps[1] - s_bias_dps[1];
    s_data.gyro_dps[2] = imu->gyro_dps[2] - s_bias_dps[2];
    s_data.dt_s = dt_s;
    s_data.timestamp_us = timestamp_us;

    ins_mahony_update(s_data.gyro_dps, s_data.accel_g, dt_s);
    ins_quaternion_to_euler();
}

const ins_data_t *ins_data(void)
{
    return &s_data;
}

void ins_reset_yaw(void)
{
    const float half_yaw = -0.5f * s_data.yaw_deg * INS_DEG2RAD;
    const float c = cosf(half_yaw);
    const float s = sinf(half_yaw);
    const float w = s_data.q[0];
    const float x = s_data.q[1];
    const float y = s_data.q[2];
    const float z = s_data.q[3];

    s_data.q[0] = c * w - s * z;
    s_data.q[1] = c * x - s * y;
    s_data.q[2] = c * y + s * x;
    s_data.q[3] = c * z + s * w;

    ins_quaternion_to_euler();
}
