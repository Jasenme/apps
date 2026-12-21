#ifndef SDK_HELLO_H__
#define SDK_HELLO_H__

/* 骨架验证 sample app(原 #141 core/hello,随 #149 架构调整迁至 apps/samples):
 * 验证 apps/samples 组织约定可编译——每 app 一个目录,公开头直接放 inc/(无
 * 公开头放 inc/,源码放 src/,使能符号 RT_USING_APP_HELLO(产品 .conf 注入)。
 * 不实现任何业务组件。 */

/**
 * @brief 返回 Hello 示例的接口版本。
 * @return 示例接口版本号。
 */
int sdk_hello_version(void);

#endif
