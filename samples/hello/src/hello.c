#include <rtthread.h>
#define LOG_TAG "hello"
#include <ulog.h>

#include "hello.h"

int sdk_hello_version(void)
{
    return 1;
}

/* sample app 自注册入口(INIT_APP_EXPORT:组件初始化尾部、产品 main 之前执行),
 * 与产品 main 解耦;打印行对应 renode.markers 的 hello marker。 */
static int sdk_hello_run(void)
{
    LOG_I("hello RT-Thread app started.");
    return 0;
}

INIT_APP_EXPORT(sdk_hello_run);
