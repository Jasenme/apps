#ifndef BOARD_COMMON_CONFIG_H__
#define BOARD_COMMON_CONFIG_H__

/* Phoenix5 STM32H743 数据分区表（仅普通参数与存储用途，不含 Boot/Upgrade）。 */
#ifdef RT_USING_FAL
#define FAL_PART_TABLE                                                                 \
{                                                                                      \
    {FAL_PART_MAGIC_WORD, "bl_params", "stm32h7_onchip", 0, 256 * 1024, 0},            \
}
#endif

#endif
