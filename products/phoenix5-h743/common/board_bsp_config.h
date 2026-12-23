#ifndef BOARD_BSP_CONFIG_H__
#define BOARD_BSP_CONFIG_H__

/* Phoenix5_h743vi 板级参数：HSE=16MHz, PLL1=480MHz(SYSCLK), 主堆 RAM_D1=512KB。 */
#define STM32_SRAM_START (0x24000000U)
#define STM32_SRAM_SIZE  (512U)

#define BOARD_PLL1_M 5
#define BOARD_PLL1_N 192
#define BOARD_PLL1_P 2
#define BOARD_PLL1_Q 4
#define BOARD_PLL1_R 4

#define BOARD_PLL2_M 5
#define BOARD_PLL2_N 160
#define BOARD_PLL2_P 4
#define BOARD_PLL2_Q 8
#define BOARD_PLL2_R 4

#define BOARD_PLL3_M 5
#define BOARD_PLL3_N 160
#define BOARD_PLL3_P 4
#define BOARD_PLL3_Q 8
#define BOARD_PLL3_R 10

/* 高精度微秒定时器 */
#define HRT_TIMER TIM2

/* 无头文件循环依赖的 STM32 引脚编号宏（与 RT-Thread drv_gpio.h GET_PIN 一致）。 */
#define BOARD_PIN_NUM(port_idx, pin_idx) ((long)((port_idx) * 16 + (pin_idx)))

/* 软 I2C 引脚：PF1/PF0 (I2C2), PF14/PF15 (I2C4) */
#define BSP_I2C2_SCL_PIN BOARD_PIN_NUM(5, 1)
#define BSP_I2C2_SDA_PIN BOARD_PIN_NUM(5, 0)
#define BSP_I2C4_SCL_PIN BOARD_PIN_NUM(5, 14)
#define BSP_I2C4_SDA_PIN BOARD_PIN_NUM(5, 15)

/* 以太网 PHY 复位引脚：PC3 */
#define ETH_RESET_PIN BOARD_PIN_NUM(2, 3)

#endif
