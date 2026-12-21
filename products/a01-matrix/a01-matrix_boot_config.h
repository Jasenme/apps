#ifndef A01_MATRIX_BOOT_CONFIG_H__
#define A01_MATRIX_BOOT_CONFIG_H__

/* 当前升级传输端点为 UART2；日志使用 BSP console 设备。 */
#define CONFIG_SDK_BOOT_UPGRADE_ENDPOINT "uart2"
#define CONFIG_SDK_BOOT_UPGRADE_RATE     115200U

#endif
