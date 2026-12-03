#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <stdio.h>
#include <stdint.h>

#define MPU_NODE DT_NODELABEL(mpu6050)
#define REG_WHO_AM_I 0x75
#define GRAVITY 9.80665
#define RAD_TO_DEG 57.2957795

static const struct device *const mpu = DEVICE_DT_GET(MPU_NODE);
static const struct i2c_dt_spec mpu_i2c = I2C_DT_SPEC_GET(MPU_NODE);

int main(void)
{
    struct sensor_value accel[3];
    struct sensor_value gyro[3];
    struct sensor_value temperature;
    uint8_t who_am_i;
    int rc;

    if (!device_is_ready(mpu) || !i2c_is_ready_dt(&mpu_i2c)) {
        printf("MPU6050 or I2C bus is not ready\n");
        return 0;
    }

    rc = i2c_reg_read_byte_dt(&mpu_i2c, REG_WHO_AM_I, &who_am_i);
    if (rc != 0) {
        printf("WHO_AM_I read failed: %d\n", rc);
        return 0;
    }

    printf("MPU6050: Address: 0x%02X, WHO_AM_I: 0x%02X\n",
           mpu_i2c.addr, who_am_i);

    while (1) {
        rc = sensor_sample_fetch(mpu);
        if (rc == 0) {
            rc = sensor_channel_get(mpu, SENSOR_CHAN_ACCEL_XYZ, accel);
        }
        if (rc == 0) {
            rc = sensor_channel_get(mpu, SENSOR_CHAN_GYRO_XYZ, gyro);
        }
        if (rc == 0) {
            rc = sensor_channel_get(mpu, SENSOR_CHAN_DIE_TEMP, &temperature);
        }

        if (rc == 0) {
            printf("MPU6050: Accel (g): X=%.2f Y=%.2f Z=%.2f | "
                   "Gyro (deg/s): X=%.2f Y=%.2f Z=%.2f | Temp=%.1f C\n",
                   sensor_value_to_double(&accel[0]) / GRAVITY,
                   sensor_value_to_double(&accel[1]) / GRAVITY,
                   sensor_value_to_double(&accel[2]) / GRAVITY,
                   sensor_value_to_double(&gyro[0]) * RAD_TO_DEG,
                   sensor_value_to_double(&gyro[1]) * RAD_TO_DEG,
                   sensor_value_to_double(&gyro[2]) * RAD_TO_DEG,
                   sensor_value_to_double(&temperature));
        } else {
            printf("MPU6050 read failed: %d\n", rc);
        }

        k_sleep(K_SECONDS(1));
    }

    return 0;
}
