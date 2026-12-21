#ifndef A01_MATRIX_BSP_CONFIG_H__
#define A01_MATRIX_BSP_CONFIG_H__

/* a01 reference board uses a 25 MHz HSE; select the approved 168 MHz profile.
 */
#define CONFIG_SYSCLK_HZ 168000000
#define CONFIG_HSE_HZ    25000000

/* 产品带值 board 事实(#162)。.conf 只保留 =y 使能开关。
 * USART1 控制台接 PA9/PA10，USART2 OTA 接 PD5/PD6；AF
 * 和设备名由芯片层事实表提供。 */
#define CONFIG_UART1_TX_PORT      GPIO_PORT_A
#define CONFIG_UART1_TX_PIN       GPIO_PIN_9
#define CONFIG_UART1_RX_PORT      GPIO_PORT_A
#define CONFIG_UART1_RX_PIN       GPIO_PIN_10
#define CONFIG_UART1_IRQ_PRIORITY 6

#define CONFIG_UART2_TX_PORT GPIO_PORT_D
#define CONFIG_UART2_TX_PIN  GPIO_PIN_5
#define CONFIG_UART2_RX_PORT GPIO_PORT_D
#define CONFIG_UART2_RX_PIN  GPIO_PIN_6

/* DMA RX half-buffer sizes for the console and UART2 OTA transport. */
#define BSP_UART1_DMA_PING_BUFSIZE 64
#define BSP_UART2_DMA_PING_BUFSIZE 64

/* PWM1 使用 TIM1_CH1 的芯片引脚事实（默认 PA8/AF1）；分频只在产品
 * 参数面定义一次，由 RTT PWM 注册组装直接消费。 */
#define CONFIG_PWM1_PRESCALER 15

/* 原理图将 I2C1 接至 PB8/PB9（芯片默认 PB6/PB7），由产品覆盖引脚；
 * AF、设备名、中断和 DMA 请求仍由芯片事实表提供。 */
#define CONFIG_I2C1_SCL_PORT     GPIO_PORT_B
#define CONFIG_I2C1_SCL_PIN      GPIO_PIN_8
#define CONFIG_I2C1_SDA_PORT     GPIO_PORT_B
#define CONFIG_I2C1_SDA_PIN      GPIO_PIN_9
#define CONFIG_I2C1_BUS_SPEED    400000
#define CONFIG_I2C1_IRQ_PRIORITY 5

/* a01-matrix MPU-6050 wiring: 7-bit I2C address and shared PF10 data-ready IRQ.
 */
#define CONFIG_MPU6050_I2C_BUS_NAME "i2c1"
#define CONFIG_MPU6050_I2C_ADDRESS  0x68
#define CONFIG_MPU6050_INT_PIN      GET_PIN(F, 10)

/* 原理图 U24: W25Q128JV 接 SPI3(PB3/PB4/PB5), CS 接 PG6。 */
#define CONFIG_SPI3_MODE         (RT_SPI_MODE_3 | RT_SPI_MSB)
#define CONFIG_SPI3_MAX_HZ       10000000
#define CONFIG_SPI3_DATA_WIDTH   8
#define CONFIG_SPI3_IRQ_PRIORITY 4
#define CONFIG_SPI_NOR_CS_PIN    GET_PIN(G, 6)

/* 产品外接 W25Q128JV 的容量与擦除粒度；FAL 表由芯片端口汇总。 */
#ifdef RT_USING_SFUD
#define PRODUCT_FAL_SPI_NOR_CAPACITY   (16U * 1024U * 1024U)
#define PRODUCT_FAL_SPI_NOR_ERASE_SIZE (4U * 1024U)
#endif

/* 原理图 Sheet 7 的 CAN 收发器接 STM32F407 CAN2：PB13=TX、PB12=RX。
 * 收发器电源由 J40 控制；Renode 虚拟总线不依赖该跳帽。 */
#define CONFIG_CAN2_TX_PORT      GPIO_PORT_B
#define CONFIG_CAN2_TX_PIN       GPIO_PIN_13
#define CONFIG_CAN2_RX_PORT      GPIO_PORT_B
#define CONFIG_CAN2_RX_PIN       GPIO_PIN_12
#define CONFIG_CAN2_IRQ_PRIORITY 5

/* console 是产品选择，不由芯片层提供 fallback。board.c 会验证该设备已注册，
 * 再将其绑定为 RT-Thread console。 */
#define CONFIG_CONSOLE_DEVICE_NAME "uart1"

#endif
