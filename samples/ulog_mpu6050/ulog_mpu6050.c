#include <drivers/sensor.h>
#include <rtdevice.h>
#include <rtthread.h>

#define LOG_TAG "ulog_mpu6050"
#include <rtdbg.h>

#include "uorb.h"
#include "msg_header/mpu6050_sample.h"

ORB_DEFINE(mpu6050_sample);

#define MPU6050_SAMPLE_RATE_HZ 20U

typedef struct {
    rt_device_t accel;
    rt_device_t gyro;
    rt_device_t temperature;
    rt_thread_t thread;
} sample_context_t;

static sample_context_t *context(void)
{
    static sample_context_t _ctx;
    return &_ctx;
}

static void sample_thread(void *parameter)
{
    sample_context_t *ctx = context();
    struct rt_sensor_data accel_data;
    struct rt_sensor_data gyro_data;
    struct rt_sensor_data temperature_data;
    mpu6050_sample_s message;

    (void)parameter;
    for (;;)
    {
        if (rt_device_read(ctx->accel, 0, &accel_data, 1) != 1 ||
            rt_device_read(ctx->gyro, 0, &gyro_data, 1) != 1 ||
            rt_device_read(ctx->temperature, 0, &temperature_data, 1) != 1)
        {
            LOG_W("MPU6050 sample read failed");
            rt_thread_mdelay(1000U / MPU6050_SAMPLE_RATE_HZ);
            continue;
        }

        message.timestamp = (uint64_t)rt_tick_get_millisecond() * 1000ULL;
        message.accel_mg[0] = accel_data.data.acce.x;
        message.accel_mg[1] = accel_data.data.acce.y;
        message.accel_mg[2] = accel_data.data.acce.z;
        message.gyro_mdps[0] = gyro_data.data.gyro.x;
        message.gyro_mdps[1] = gyro_data.data.gyro.y;
        message.gyro_mdps[2] = gyro_data.data.gyro.z;
        message.temperature_centi_c = temperature_data.data.temp * 10;
        (void)uorb_publish(ORB_ID(mpu6050_sample), &message);
        rt_thread_mdelay(1000U / MPU6050_SAMPLE_RATE_HZ);
    }
}

static int ulog_mpu6050_init(void)
{
    sample_context_t *ctx = context();
    ctx->accel = rt_device_find("acce_mpu");
    ctx->gyro = rt_device_find("gyro_mpu");
    ctx->temperature = rt_device_find("temp_mpu");
    if (ctx->accel == RT_NULL || ctx->gyro == RT_NULL || ctx->temperature == RT_NULL)
    {
        LOG_E("MPU6050 sensor devices are unavailable");
        return -RT_ENOSYS;
    }

    if (rt_device_open(ctx->accel, RT_DEVICE_FLAG_RDONLY) != RT_EOK ||
        rt_device_open(ctx->gyro, RT_DEVICE_FLAG_RDONLY) != RT_EOK ||
        rt_device_open(ctx->temperature, RT_DEVICE_FLAG_RDONLY) != RT_EOK)
    {
        LOG_E("MPU6050 sensor open failed");
        return -RT_ERROR;
    }
    (void)rt_device_control(
        ctx->accel, RT_SENSOR_CTRL_SET_ODR, (void *)(rt_ubase_t)MPU6050_SAMPLE_RATE_HZ);
    (void)uorb_advertise(ORB_ID(mpu6050_sample));
    ctx->thread = rt_thread_create("mpu_ulog", sample_thread, RT_NULL, 1024, 18, 10);
    if (ctx->thread == RT_NULL)
    {
        return -RT_ENOMEM;
    }
    return rt_thread_startup(ctx->thread);
}

INIT_APP_EXPORT(ulog_mpu6050_init);
