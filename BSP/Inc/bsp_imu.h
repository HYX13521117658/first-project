//
// Created by HYX on 2026/11/24.
//

#ifndef PROJECT1_BSP_IMU_H
#define PROJECT1_BSP_IMU_H

#include "main.h"
#include "spi.h"




#define IMU_GYRO_CHIP_ID        0x00
#define IMU_GYRO_RATE_X_L       0x02
#define IMU_GYRO_RANGE          0x0F
#define IMU_GYRO_BANDWIDTH      0x10
#define IMU_GYRO_LPM1           0x11

#define IMU_ACC_CHIP_ID         0x00
#define IMU_ACC_X_L             0x12
#define IMU_ACC_CONF            0x40
#define IMU_ACC_RANGE           0x41
#define IMU_ACC_PWR_CONF        0x7C
#define IMU_ACC_PWR_CTRL        0x7D

#define IMU_GYRO_ID_VALUE       0x0F
#define IMU_ACC_ID_VALUE        0x1E

#define IMU_GYRO_RANGE_1000DPS  0x01
#define IMU_ACC_RANGE_6G        0x01
#define IMU_ACC_CONF_1600HZ_NORMAL  0xAC
#define IMU_GYRO_BANDWIDTH_1000HZ   0x02

#define IMU_GYRO_DPS_PER_LSB    (1000.0f / 32768.0f)
#define IMU_ACC_G_PER_LSB       (6.0f / 32768.0f)

#define IMU_ERR_GYRO_ID         0x01
#define IMU_ERR_ACC_ID          0x02
#define IMU_ERR_GYRO_RANGE      0x03
#define IMU_ERR_ACC_RANGE       0x04
#define IMU_ERR_ACC_CONF        0x05
#define IMU_ERR_GYRO_CONF       0x06

typedef struct {
    int16_t raw_gyro[3];
    int16_t raw_acc[3];
    float  gyro_dps[3];
    float   acc_g[3];
} imu_data_t;

uint8_t bsp_imu_init(void);
uint8_t bsp_imu_update(void);
const imu_data_t *bsp_imu_get_data(void);

#endif

