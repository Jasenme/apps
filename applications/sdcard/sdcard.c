#define LOG_TAG "sdcard"
#include <rtdbg.h>

#include <dfs_fs.h>
#include <rtdevice.h>
#include <rtthread.h>

#define SDCARD_DEVICE_NAME          "sd"
#define SDCARD_MOUNT_POINT          "/"
#define SDCARD_MOUNT_RETRIES        20
#define SDCARD_MOUNT_RETRY_DELAY_MS 100

static int sdcard_mount(void)
{
    rt_uint32_t attempt;
    rt_bool_t device_found = RT_FALSE;
    rt_err_t mount_result = -RT_ERROR;

    for (attempt = 0; attempt < SDCARD_MOUNT_RETRIES; attempt++)
    {
        if (rt_device_find(SDCARD_DEVICE_NAME) != RT_NULL)
        {
            device_found = RT_TRUE;
            mount_result =
                dfs_mount(SDCARD_DEVICE_NAME, SDCARD_MOUNT_POINT, "elm", 0, 0);
            if (mount_result == RT_EOK)
            {
                LOG_I(
                    "mounted device %s at %s", SDCARD_DEVICE_NAME, SDCARD_MOUNT_POINT);
                return RT_EOK;
            }
        }

        rt_thread_mdelay(SDCARD_MOUNT_RETRY_DELAY_MS);
    }

    if (device_found)
    {
        LOG_E("mount failed: device=%s fs=elm rc=%d errno=%d",
            SDCARD_DEVICE_NAME,
            mount_result,
            rt_get_errno());
    }
    else
    {
        LOG_W("block device %s unavailable; mount skipped", SDCARD_DEVICE_NAME);
    }

    return -RT_ERROR;
}

INIT_APP_EXPORT(sdcard_mount);
