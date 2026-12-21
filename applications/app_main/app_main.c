#include "app_main.h"
#include "client.h"

/* RT-Thread main 线程入口；产品业务由应用模块提供。 */
int main(void)
{
    return app_main();
}

int app_main(void)
{
    return sdk_confirm_trial_boot();
}
