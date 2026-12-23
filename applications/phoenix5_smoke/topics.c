#include "uorb.h"
#include "msg_header/uav_log_message.h"

/* M722 ORB_DEFINE 使用 C99 嵌套指定初始化，需在 C 编译单元实例化。 */
ORB_DEFINE(uav_log_message);
