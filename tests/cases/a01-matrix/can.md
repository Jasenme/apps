# a01-matrix CAN 仿真验收用例

## 验证要求

`REQ-PROD-A01-CAN-001`：STM32F407 app ELF 使用 RT-Thread CAN device API，通过 CAN1/CAN2 在 Renode CANHub 模型上完成双向标准帧传输，并校验帧 ID、类型、长度和数据。

本用例覆盖目标 ELF、STM32F407 BSP CAN 初始化、RT-Thread CAN 驱动路径和 Renode CAN 模型之间的集成。它不证明真实引脚、电平、收发器、电气时序或实板中断特性。

## TC-PROD-A01-CAN-RENODE-001

- **环境**：Renode，STM32F407ZG ELF 仿真。
- **前置条件**：Docker 中的锁定 SDK 工具链和宿主机 Renode 已安装；无需连接开发板。
- **输入**：测试 profile 打开 CAN1 和 CAN smoke；关闭 Renode 未建模的 SDIO/SD 卡路径。
- **步骤**：统一入口为测试 profile 创建隔离产品副本，执行标准 app 构建，再启动 Renode 并连接 CAN1/CAN2 至 CANHub。
- **预期结果**：启动、CAN1→CAN2、CAN2→CAN1 和完成 marker 均命中，Renode 无 CPU fault 特征。
- **自动化入口**：

  ```sh
  python3 platform/scripts/testing/test.py run \
    --case-id TC-PROD-A01-CAN-RENODE-001
  ```

- **证据**：统一运行目录内的临时配置、构建日志、Renode 原始日志和结构化 marker 报告，位于 `output/runs/testing/simulation/a01-matrix/<run-id>/`。
- **证据边界**：通过只代表 Renode 模型下的目标外设交互。实板验收需另建 `board` 环境用例；不能由本结果替代。
