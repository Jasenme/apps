#include <rtthread.h>
#include "osal_os.h"
#include "uart.h"
#include "uorb.h"
#include "uav_log.h"
#include "crc32.h"
#include "cJSON.h"
#include "uavcan/canard.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Waddress-of-packed-member"
#include "hlink/mavlink/chcnav/mavlink.h"
#pragma GCC diagnostic pop

#ifndef MODULE_NAME
#define MODULE_NAME "smoke"
#endif

namespace {
class SmokeProbe {
public:
    explicit SmokeProbe(int value) : value_(value) {}
    int value() const { return value_; }
private:
    int value_;
};

SmokeProbe g_probe(42);
CanardInstance g_canard;
uint8_t g_canard_mem[1024];

bool canard_should_accept(const CanardInstance *ins, uint64_t *sig, uint16_t data_type_id,
                          CanardTransferType transfer_type, uint8_t source_node_id)
{
    (void)ins; (void)sig; (void)data_type_id; (void)transfer_type; (void)source_node_id;
    return false;
}

void canard_on_rx(CanardInstance *ins, CanardRxTransfer *transfer)
{
    (void)ins; (void)transfer;
}
}  // namespace

extern "C" int main(void)
{
    fortress_log_init();
    FORTRESS_INFO("phoenix5-h743 smoke probe=%d ts=%lu\n",
                  g_probe.value(), static_cast<unsigned long>(osal_get_timestamp()));

    /* 显式引用 Serial V2 改造后的 cpp_hal CUART */
    CUART uart("uart1", 115200);
    (void)uart;

    /* 显式引用 CRC32、cJSON、libcanard (UAVCAN) 与 HLink */
    uint8_t sample[] = {'o', 'k'};
    volatile uint32_t crc = crc32(sample, sizeof(sample));
    (void)crc;

    cJSON *root = cJSON_CreateObject();
    if (root != nullptr)
    {
        cJSON_Delete(root);
    }

    canardInit(&g_canard, g_canard_mem, sizeof(g_canard_mem),
               canard_on_rx, canard_should_accept, nullptr);

    mavlink_message_t msg;
    mavlink_msg_heartbeat_pack(1, 1, &msg, 2, 3, 0, 0, 4, 0);
    (void)msg;

    while (1)
    {
        rt_thread_mdelay(1000);
    }
    return 0;
}
