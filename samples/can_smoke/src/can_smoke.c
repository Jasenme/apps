#include <drivers/dev_can.h>
#include <rtdevice.h>
#include <rtthread.h>
#include <stm32f4xx_hal.h>
#define LOG_TAG "can_smoke"
#include <ulog.h>

#define CAN_SMOKE_ID 0x321U

static rt_err_t can_smoke_configure(rt_device_t device)
{
    rt_err_t result;

    result =
        rt_device_control(device, RT_CAN_CMD_SET_BAUD, (void *)(rt_ubase_t)CAN500kBaud);
    if (result != RT_EOK)
    {
        return result;
    }

    return rt_device_control(device, RT_CAN_CMD_START, (void *)(rt_ubase_t)1U);
}

static rt_err_t can_smoke_exchange(
    rt_device_t sender, rt_device_t receiver, const rt_uint8_t payload[4])
{
    struct rt_can_msg tx = {0};
    struct rt_can_msg rx = {0};
    rt_ssize_t transferred;

    tx.id = CAN_SMOKE_ID;
    tx.ide = RT_CAN_STDID;
    tx.rtr = RT_CAN_DTR;
    tx.len = 4U;
    rt_memcpy(tx.data, payload, tx.len);

    /* The Renode STMCAN model delivers frames but does not always raise TX done. */
    (void)rt_device_write(sender, 0, &tx, sizeof(tx));

    rx.hdr_index = -1;
    transferred = rt_device_read(receiver, 0, &rx, sizeof(rx));
    if (transferred != sizeof(rx) || rx.id != CAN_SMOKE_ID || rx.ide != RT_CAN_STDID ||
        rx.rtr != RT_CAN_DTR || rx.len != tx.len ||
        rt_memcmp(rx.data, payload, tx.len) != 0)
    {
        LOG_E("CAN_RENODE:RX:bytes=%d id=0x%x ide=%u rtr=%u len=%u "
              "data=%02x%02x%02x%02x",
            (int)transferred,
            rx.id,
            rx.ide,
            rx.rtr,
            rx.len,
            rx.data[0],
            rx.data[1],
            rx.data[2],
            rx.data[3]);
        return -RT_ERROR;
    }

    return RT_EOK;
}

static int can_smoke_test(void)
{
    static const rt_uint8_t can1_payload[4] = {0xA1U, 0x02U, 0x03U, 0x04U};
    static const rt_uint8_t can2_payload[4] = {0xB1U, 0x12U, 0x13U, 0x14U};
    rt_device_t can1 = RT_NULL;
    rt_device_t can2 = RT_NULL;
    rt_err_t result = -RT_ERROR;
    rt_bool_t can1_opened = RT_FALSE;
    rt_bool_t can2_opened = RT_FALSE;

    can1 = rt_device_find("can1");
    can2 = rt_device_find("can2");
    if (can1 == RT_NULL || can2 == RT_NULL)
    {
        goto cleanup;
    }

    if (rt_device_open(can1,
            RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_RX | RT_DEVICE_FLAG_INT_TX) !=
        RT_EOK)
    {
        goto cleanup;
    }
    can1_opened = RT_TRUE;
    if (rt_device_open(can2,
            RT_DEVICE_OFLAG_RDWR | RT_DEVICE_FLAG_INT_RX | RT_DEVICE_FLAG_INT_TX) !=
        RT_EOK)
    {
        goto cleanup;
    }
    can2_opened = RT_TRUE;

    if (can_smoke_configure(can1) != RT_EOK || can_smoke_configure(can2) != RT_EOK)
    {
        goto cleanup;
    }

    /* Renode STMCAN keeps its SCE line asserted after a status error. */
    HAL_NVIC_DisableIRQ(CAN1_SCE_IRQn);
    HAL_NVIC_DisableIRQ(CAN2_SCE_IRQn);

    if (can_smoke_exchange(can1, can2, can1_payload) != RT_EOK)
    {
        LOG_E("CAN_RENODE:CAN1_TO_CAN2:FAIL");
        goto cleanup;
    }
    LOG_I("CAN_RENODE:CAN1_TO_CAN2:PASS");

    if (can_smoke_exchange(can2, can1, can2_payload) != RT_EOK)
    {
        LOG_E("CAN_RENODE:CAN2_TO_CAN1:FAIL");
        goto cleanup;
    }
    LOG_I("CAN_RENODE:CAN2_TO_CAN1:PASS");
    result = RT_EOK;

cleanup:
    if (can2_opened)
    {
        rt_device_close(can2);
    }
    if (can1_opened)
    {
        rt_device_close(can1);
    }
    if (result == RT_EOK)
    {
        LOG_I("CAN_RENODE:PASS");
    }
    else
    {
        LOG_E("CAN_RENODE:FAIL");
    }
    return result;
}

/* Compiled only in the temporary Renode test configuration; not in product images. */
INIT_APP_EXPORT(can_smoke_test);
