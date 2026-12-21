/*
 * Copyright (c) 2026, MATRIX DEV TEAM
 * SPDX-License-Identifier: Apache-2.0
 *
 * Optional MSH read/write/erase smoke test for the reserved blank NOR partition.
 */
#include <string.h>

#include <fal.h>
#include <finsh.h>
#include <rtthread.h>

#define LOG_TAG "nor_smoke"
#include <rtdbg.h>

#define NOR_TEST_CHUNK_SIZE 256U

static int fal_nor_smoke(int argc, char **argv)
{
    const struct fal_partition *partition;
    uint8_t actual[NOR_TEST_CHUNK_SIZE];
    uint8_t expected[NOR_TEST_CHUNK_SIZE];
    rt_size_t partition_size;
    rt_size_t offset;

    RT_UNUSED(argc);
    RT_UNUSED(argv);

    if (fal_init() <= 0)
    {
        LOG_E("FAL initialization failed");
        return -RT_ERROR;
    }

    partition = fal_partition_find("nor_test");
    if (partition == RT_NULL || partition->len < sizeof(expected) ||
        partition->len % sizeof(actual) != 0)
    {
        LOG_E("nor_test partition missing or has invalid size");
        return -RT_ERROR;
    }
    partition_size = partition->len;

    for (offset = 0; offset < partition_size; offset += NOR_TEST_CHUNK_SIZE)
    {
        if (fal_partition_read(partition, offset, actual, sizeof(actual)) !=
            (int)sizeof(actual))
        {
            LOG_E("initial read failed at offset 0x%04x", offset);
            return -RT_ERROR;
        }
        for (rt_size_t index = 0; index < sizeof(actual); ++index)
        {
            if (actual[index] != 0xFFU)
            {
                LOG_E("nor_test is not blank; no erase performed");
                return -RT_ERROR;
            }
        }
    }

    for (rt_size_t index = 0; index < sizeof(expected); ++index)
        expected[index] = (uint8_t)(index ^ 0xA5U);

    if (fal_partition_erase(partition, 0, partition_size) != (int)partition_size)
    {
        LOG_E("partition erase failed");
        return -RT_ERROR;
    }
    if (fal_partition_write(partition, 0, expected, sizeof(expected)) !=
        (int)sizeof(expected))
    {
        (void)fal_partition_erase(partition, 0, partition_size);
        LOG_E("pattern write failed");
        return -RT_ERROR;
    }
    if (fal_partition_read(partition, 0, actual, sizeof(actual)) !=
            (int)sizeof(actual) ||
        memcmp(actual, expected, sizeof(actual)) != 0)
    {
        (void)fal_partition_erase(partition, 0, partition_size);
        LOG_E("read-back mismatch");
        return -RT_ERROR;
    }
    if (fal_partition_erase(partition, 0, partition_size) != (int)partition_size)
    {
        LOG_E("cleanup erase failed");
        return -RT_ERROR;
    }

    for (offset = 0; offset < partition_size; offset += NOR_TEST_CHUNK_SIZE)
    {
        if (fal_partition_read(partition, offset, actual, sizeof(actual)) !=
            (int)sizeof(actual))
        {
            LOG_E("post-cleanup read failed");
            return -RT_ERROR;
        }
        for (rt_size_t index = 0; index < sizeof(actual); ++index)
        {
            if (actual[index] != 0xFFU)
            {
                LOG_E("cleanup verification failed");
                return -RT_ERROR;
            }
        }
    }

    LOG_I("NOR read/write/erase passed; nor_test restored blank");
    return RT_EOK;
}

MSH_CMD_EXPORT(fal_nor_smoke, verify read write erase on the reserved NOR sector);
