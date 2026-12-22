//
// Created by HYX on 2026/12/3.
//
#ifndef PROJECT1_BSP_INS_H
#define PROJECT1_BSP_INS_H
#include <stdint.h>

#include "bsp_imu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float q[4];
    float roll_deg;
    float pitch_deg;
    float yaw_deg;
    float gyro_dps[3];
    float accel_g[3];
    float dt_s;
    uint64_t timestamp_us;
} ins_data_t;

void ins_init(const imu_data_t *imu);

void ins_set_gyro_bias(const float bias_dps[3]);

void ins_update(const imu_data_t *imu, uint64_t timestamp_us);

const ins_data_t *ins_data(void);

void ins_reset_yaw(void);

#ifdef __cplusplus
}
#endif
#endif
