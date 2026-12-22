#include "bsp_imu.h"
#include "spi.h"


#define IMU_SPI_TIMEOUT   10
#define IMU_ACC_RANGE_6G_CODE   0x01
#define IMU_GYRO_RANGE_CODE     0x01

#define IMU_ACC_CS_LOW()    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET)
#define IMU_ACC_CS_HIGH()   HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET)
#define IMU_GYRO_CS_LOW()   HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET)
#define IMU_GYRO_CS_HIGH()  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET)

static imu_data_t s_imu;

static uint8_t imu_acc_read(uint8_t reg)
{
    uint8_t addr = reg | 0x80;
    uint8_t dummy, val;

    IMU_ACC_CS_LOW();
    HAL_SPI_Transmit(&hspi2, &addr, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, &dummy, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, &val, 1, IMU_SPI_TIMEOUT);
    IMU_ACC_CS_HIGH();

    return val;
}

static void imu_acc_write(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = { (uint8_t)(reg & 0x7F), val };

    IMU_ACC_CS_LOW();
    HAL_SPI_Transmit(&hspi2, buf, 2, IMU_SPI_TIMEOUT);
    IMU_ACC_CS_HIGH();
}

static uint8_t imu_gyro_read(uint8_t reg)
{
    uint8_t addr = reg | 0x80;
    uint8_t dummy, val;

    IMU_GYRO_CS_LOW();
    HAL_SPI_Transmit(&hspi2, &addr, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, &dummy, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, &val, 1, IMU_SPI_TIMEOUT);
    IMU_GYRO_CS_HIGH();

    return val;
}

static void imu_gyro_write(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = { (uint8_t)(reg & 0x7F), val };

    IMU_GYRO_CS_LOW();
    HAL_SPI_Transmit(&hspi2, buf, 2, IMU_SPI_TIMEOUT);
    IMU_GYRO_CS_HIGH();
}

static void imu_gyro_read_rate(int16_t out[3])
{
    uint8_t addr = IMU_GYRO_RATE_X_L | 0x80;
    uint8_t dummy;
    uint8_t buf[6];
    IMU_GYRO_CS_LOW();
    HAL_SPI_Transmit(&hspi2, &addr, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, &dummy, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, buf, 6, IMU_SPI_TIMEOUT);
    IMU_GYRO_CS_HIGH();
    out[0] = (int16_t)((buf[1] << 8) | buf[0]);
    out[1] = (int16_t)((buf[3] << 8) | buf[2]);
    out[2] = (int16_t)((buf[5] << 8) | buf[4]);
}

static void imu_acc_read_xyz(int16_t out[3])
{
    uint8_t addr = IMU_ACC_X_L | 0x80;
    uint8_t dummy;
    uint8_t buf[6];

    IMU_ACC_CS_LOW();
    HAL_SPI_Transmit(&hspi2, &addr, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, &dummy, 1, IMU_SPI_TIMEOUT);
    HAL_SPI_Receive(&hspi2, buf, 6, IMU_SPI_TIMEOUT);
    IMU_ACC_CS_HIGH();

    out[0] = (int16_t)((buf[1] << 8) | buf[0]);
    out[1] = (int16_t)((buf[3] << 8) | buf[2]);
    out[2] = (int16_t)((buf[5] << 8) | buf[4]);
}

uint8_t bsp_imu_init(void)
{
    IMU_ACC_CS_HIGH();
    IMU_GYRO_CS_HIGH();
    HAL_Delay(10);

    IMU_ACC_CS_LOW();
    HAL_Delay(1);
    IMU_ACC_CS_HIGH();
    HAL_Delay(1);
    (void)imu_acc_read(IMU_ACC_CHIP_ID);
    if (imu_acc_read(IMU_ACC_CHIP_ID) != IMU_ACC_ID_VALUE) {
        return IMU_ERR_ACC_ID;
    }
    if (imu_gyro_read(IMU_GYRO_CHIP_ID) != IMU_GYRO_ID_VALUE) {
        return IMU_ERR_GYRO_ID;
    }

    imu_acc_write(IMU_ACC_PWR_CONF, 0x00);
    HAL_Delay(1);
    imu_acc_write(IMU_ACC_PWR_CTRL, 0x04);
    HAL_Delay(5);
    imu_acc_write(IMU_ACC_CONF, IMU_ACC_CONF_1600HZ_NORMAL);
    HAL_Delay(5);

    imu_acc_write(IMU_ACC_RANGE,(uint8_t)((imu_acc_read(IMU_ACC_RANGE) & 0xFC) | IMU_ACC_RANGE_6G_CODE));
    HAL_Delay(1);
    imu_gyro_write(IMU_GYRO_LPM1, 0x00);
    HAL_Delay(1);
    imu_gyro_write(IMU_GYRO_BANDWIDTH, IMU_GYRO_BANDWIDTH_1000HZ);
    HAL_Delay(1);
    imu_gyro_write(IMU_GYRO_RANGE,(uint8_t)((imu_gyro_read(IMU_GYRO_RANGE) & 0xF8) | IMU_GYRO_RANGE_CODE));
    HAL_Delay(1);
    if ((imu_acc_read(IMU_ACC_RANGE) & 0x03) != IMU_ACC_RANGE_6G_CODE)
    {
        return IMU_ERR_ACC_RANGE;
    }
    if ((imu_gyro_read(IMU_GYRO_RANGE) & 0x07) != IMU_GYRO_RANGE_CODE)
    {
        return IMU_ERR_GYRO_RANGE;
    }
    if (imu_acc_read(IMU_ACC_CONF) != IMU_ACC_CONF_1600HZ_NORMAL)
    {
        return IMU_ERR_ACC_CONF;
    }
    if ((imu_gyro_read(IMU_GYRO_BANDWIDTH) & 0x7F) != IMU_GYRO_BANDWIDTH_1000HZ)
    {
        return IMU_ERR_GYRO_CONF;
    }
    HAL_Delay(30);

    return 0;
}

uint8_t bsp_imu_update(void)
{
    imu_gyro_read_rate(s_imu.raw_gyro);
    imu_acc_read_xyz(s_imu.raw_acc);

    for (uint8_t i = 0; i < 3; i++) {
        s_imu.gyro_dps[i] = (float)s_imu.raw_gyro[i] * IMU_GYRO_DPS_PER_LSB;
        s_imu.acc_g[i]    = (float)s_imu.raw_acc[i]    * IMU_ACC_G_PER_LSB;
    }

    return 0;
}

const imu_data_t *bsp_imu_get_data(void)
{
    return &s_imu;
}

