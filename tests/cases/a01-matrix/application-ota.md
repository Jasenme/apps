# a01-matrix 应用 OTA 验收用例

## 目的与来源

验证 `a01-matrix` 通过产品 UART2 升级通道安装应用镜像，并在 Loader 拒绝无效镜像时保留当前应用。行为依据为 `$SDK_ROOT/docs/testing/BMIMAGE-v3应用升级验证规格-2026-10-27.md`，本文件描述可执行用例，不替代规格。

验证目标板：STM32F407ZG，参考板 `a01-matrix-reference`。产品仓中的逻辑板卡和场景信息由 `tests/profiles/a01-matrix-f407.json` 提供；场景代码位于 `tests/scripts/a01-matrix/application-ota/case.py`；开发机的串口、探针和工具路径由硬件执行器本地配置提供。

## 验证要求

| 要求 ID | 外部可观察行为 | 来源 |
| --- | --- | --- |
| `REQ-PROD-A01-OTA-001` | 有效应用包经 UART2 安装；复位后 UART1 输出目标版本，且该版本不同于升级前基线。 | BMIMAGE v3 规格：Implementation Decisions、Testing Decisions |
| `REQ-PROD-A01-OTA-002` | 无效应用包被 Loader 拒绝；复位后原基线应用仍启动并由 UART1 输出原版本。 | BMIMAGE v3 规格：Implementation Decisions、Testing Decisions |
| `REQ-PROD-A01-OTA-003` | Boot 按当前 debug/release 策略只接受许可的加密与签名组合；混合模式始终拒绝。 | BMIMAGE v3 规格：Implementation Decisions、Testing Decisions |
| `REQ-PROD-A01-OTA-004` | 应用确认提交候选 rollback counter；未确认候选达到启动上限后恢复旧应用，且已提交 counter 不倒退。 | BMIMAGE v3 规格：Implementation Decisions |
| `REQ-PROD-A01-OTA-005` | 安装在任一已记录 Flash/metadata 写擦边界中断后可恢复，启动选择只能是完整旧镜像或完整候选镜像。 | BMIMAGE v3 规格：Implementation Decisions |
| `REQ-PROD-A01-OTA-006` | 记录 10 次冷启动的 Boot 验签 cycles/HCLK 和 handoff；NRST 到 handoff 的墙钟时间需要外部时间戳采集。 | BMIMAGE v3 规格：Implementation Decisions |

每个环境下的用例有独立 Case ID，但复用相同的验证要求 ID。宿主结果不表示真板 OTA 通过。

## 自动化关联

用例到需求、实现、配置和执行器的映射以产品仓 `tests/catalog.json` 为登记入口。列出用例：

```sh
python3 "$SDK_ROOT/platform/scripts/testing/test.py" --product-root "$PRODUCT_ROOT" list
```

宿主用例通过统一入口运行宿主测试聚合；板级用例默认只做配置预检。板级实际执行必须显式加 `--execute --allow-reset`。

## 用例

每个 Case ID 独立成节，并按目录顺序排列。每节统一使用“验证要求、环境、前置条件、输入、步骤、预期结果、自动化入口、证据”八个字段；共用流程也在各自条目中写明。

### TC-PROD-A01-OTA-001 — 宿主：有效升级

- **验证要求**：`REQ-PROD-A01-OTA-001`
- **环境**：宿主机；生产 Loader C 路径；受控 Flash 和升级端口模型。
- **前置条件**：编译器、CrapCheck 和 Python 测试依赖可用；测试密钥仅使用仓库中的公开测试向量；模型中的主 Flash 保存基线应用，候选区可写。
- **输入**：测试密钥签名并加密的合成应用 payload；BMIMAGE 版本字段从产品 app/boot `.conf` 读取，测试私钥不得用于发布。
- **步骤**：构造带目标产品身份和测试 payload 的加密签名包；通过 Loader 的公开升级入口提交包；检查 Loader 安装结果、模型 Flash 内容、`TRY_BOOT` 元数据和应用启动门禁。
- **预期结果**：Loader 接受包；安装后的 Flash 内容与合成目标 payload 逐字节相同；元数据指向待试启动的目标镜像；启动门禁接受该镜像。宿主模型不声称完成 MCU 复位后的运行版本验收。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-001`；统一入口会运行 SDK 宿主测试聚合；本用例由 `upgrade_application_ota` CrapCheck profile 调用生产 Loader 和 Flash harness，Unity 函数位于 `$SDK_ROOT/platform/tests/components/upgrade/loader/host/test_loader_ota.c`。原 Python 安装/拒绝矩阵仍保留用于更广的安全输入组合。
- **证据**：CrapCheck 报告、编译/运行日志、Case ID、运行 ID、包和 payload SHA-256、基线/目标版本。该证据类型标为 `host_model_validated`。

### TC-PROD-A01-OTA-002 — 真板：有效升级

- **验证要求**：`REQ-PROD-A01-OTA-001`
- **环境**：STM32F407ZG 参考板；debug unsigned Boot；UART2 升级、UART1 启动日志。
- **前置条件**：板卡身份与产品 profile 一致；板上应用可从 UART1 识别版本；有效的 `0.1.6` 应用包已生成，且其目标版本不同于现场基线；本机映射了 UART1、UART2 和所需调试器；profile 与本次运行均授权复位。
- **输入**：包头身份、签名、加密和 payload 校验均有效的目标应用包。
- **步骤**：先通过 UART1 捕获并确认基线版本；经 UART2 请求应用复位进入 Loader，再发送包；传输完成后不主动 reset，先监听 UART1 20 秒，捕获首次候选版本、确认日志和 handoff 数；然后执行一次授权 reset 并再次捕获 UART1。
- **预期结果**：Loader 接受包；无 reset 的首次启动窗口中，应用确认 API 报告成功且只出现一次候选 handoff；随后一次显式 Boot reset 仍启动候选。两个窗口都报告包目标 `0.1.6`，并不同于本次基线。目标版本与基线相同时，执行器必须在发包前阻断。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-002 --execute --allow-reset`；统一入口将用例交给硬件执行器，后者调用 `tests/scripts/a01-matrix/application-ota/case.py`。本地 mcu-tracer、串口和包路径配置见 `$SDK_ROOT/output/local/hardware/local.json`。
- **证据**：Case ID、run ID、产品/板卡/MCU、包 SHA-256、基线/目标版本、原始 UART1/UART2 日志、Loader outcome、首次确认日志、确认后复位的版本和执行阶段结果。该证据类型标为 `board`。

### TC-PROD-A01-OTA-003 — 宿主：拒绝无效升级并保留基线

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：宿主机；生产 Loader C 路径；受控 Flash 和升级端口模型。
- **前置条件**：与 `TC-PROD-A01-OTA-001` 相同，且模型已保存可识别的基线应用。
- **输入**：由有效包截断产生的代表性无效包；不得绕过 Loader 内部包校验。
- **步骤**：快照基线应用身份与内容；向 Loader 提交截断包；检查返回结果、Flash 内容和重启选择的应用身份。
- **预期结果**：Loader 拒绝包；候选内容不成为活动应用；基线应用内容、确认元数据和启动门禁结果保持不变。宿主模型不声称完成 MCU 复位后的运行版本验收。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-003`；统一入口会运行 SDK 宿主测试聚合；本用例由 `upgrade_application_ota` CrapCheck profile 调用生产 Loader 和 Flash harness，Unity 函数位于 `$SDK_ROOT/platform/tests/components/upgrade/loader/host/test_loader_ota.c`。
- **证据**：CrapCheck 报告、编译/运行日志、Case ID、运行 ID、包 SHA-256、基线身份和活动 Flash 内容摘要。该证据类型标为 `host_model_validated`。

### TC-PROD-A01-OTA-004 — 真板：拒绝无效升级并保留基线

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：板卡身份与 profile 一致；UART1 可识别当前应用版本；已准备一个截断包；执行器通过显式 `--skip-package-validation` 将无效输入送到 Loader；profile 与本次运行均授权复位。
- **输入**：无效截断包；使用主机预检绕过选项只是为了将负向输入送达 Loader，不代表跳过 Loader 的校验。
- **步骤**：捕获并确认基线版本；经 UART2 请求应用复位进入 Loader，再提交截断包并保存双向日志；确认 Loader 拒绝；复位板卡；捕获 UART1 启动日志。
- **预期结果**：Loader 明确拒绝包；复位后原基线应用仍启动，UART1 报告本次测试前采集到的同一版本；不得将传输 ACK 作为通过条件。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-004 --execute --allow-reset`；统一入口将用例交给硬件执行器，后者调用 `tests/scripts/a01-matrix/application-ota/case.py`。拒绝场景仅对此 Case ID 开启 `--skip-package-validation`。本地配置见 `$SDK_ROOT/output/local/hardware/local.json`。
- **证据**：Case ID、run ID、产品/板卡/MCU、app 与 boot 固件身份/哈希、无效包 SHA-256、基线版本、原始 UART1/UART2 日志、Loader outcome 和执行阶段结果。该证据类型标为 `board`。

### TC-PROD-A01-OTA-005 — 宿主：策略与加密签名组合

- **验证要求**：`REQ-PROD-A01-OTA-003`
- **环境**：宿主机；生产 Loader C 路径；隔离的 debug 与 release 产品配置。
- **前置条件**：宿主 C 编译器、Python 测试依赖和仓库测试密钥可用；测试只操作隔离 Flash。
- **输入**：明文无签名、仅签名、仅加密、加密加签名四种 BMIMAGE 包。
- **步骤**：分别将四种包提交到 release Loader harness；另将四种包提交到显式 debug Loader harness；检查每次安装结果和活动镜像。
- **预期结果**：release 仅接受加密加签名包；debug 仅接受明文无签名包；两种混合模式均被拒绝。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-005`；统一入口运行 SDK 宿主测试聚合，实际断言位于 `$SDK_ROOT/platform/tests/components/upgrade/loader/host/test_loader_install.py`。
- **证据**：宿主 unittest/CrapCheck 报告、每种包的算法标记、Loader 结果和活动镜像摘要。

### TC-PROD-A01-OTA-006 — 宿主：篡改和身份异常拒绝

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：宿主机；生产 Loader C 路径；受控 Flash/keystore 模型。
- **前置条件**：有效加密签名包、匹配和非匹配密钥及受控基线已准备。
- **输入**：损坏签名、错误 AES key、非匹配公钥、篡改 payload、截断包、错误 product ID、非法 TLV/IV/向量。
- **步骤**：逐项将异常包提交给 Loader harness；读取每次协议结果和复位后的启动门禁；比较活动镜像与基线。
- **预期结果**：所有异常包均被拒绝；候选内容不成为活动镜像，原基线仍可启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-006`；统一入口运行 SDK 宿主测试聚合，实际断言位于 `$SDK_ROOT/platform/tests/components/upgrade/loader/host/test_loader_install.py`。
- **证据**：宿主报告中的子用例结果、包类型、Loader 拒绝结果和基线镜像摘要。

### TC-PROD-A01-OTA-007 — 宿主：防回滚与试启动回退

- **验证要求**：`REQ-PROD-A01-OTA-004`
- **环境**：宿主机；生产 Loader、升级状态元数据和受控 Flash 模型。
- **前置条件**：受控 Flash 中有已确认基线；候选包有效且 rollback counter 高于已提交值。
- **输入**：低于已提交 counter 的包，以及安装后不调用确认 API 的有效候选。
- **步骤**：先提交低 counter 包并检查拒绝；再安装未确认候选，模拟连续启动并检查各次 Boot 选择及 metadata。
- **预期结果**：低 counter 包被拒绝；未确认候选最多试启动三次，随后恢复基线；已提交 counter 不倒退。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-007`；统一入口运行 SDK 宿主测试聚合，实际断言位于 `$SDK_ROOT/platform/tests/components/upgrade/loader/host/test_loader_install.py`。
- **证据**：宿主报告、每次启动门禁结果、试启动次数、恢复版本和提交前后 metadata。

### TC-PROD-A01-OTA-008 — 宿主：安装中断恢复边界

- **验证要求**：`REQ-PROD-A01-OTA-005`
- **环境**：宿主机；生产 Loader/metadata C 路径和受控 Flash 模型。
- **前置条件**：有效加密签名候选和已确认基线已准备；Flash harness 可在每个写擦操作后注入中断。
- **输入**：对 Loader 安装过程中记录的每个 Flash/metadata 写擦边界分别注入中断。
- **步骤**：逐个边界运行安装；在指定写擦操作后模拟中断；重建 Loader 并检查恢复后的活动镜像和 metadata。
- **预期结果**：所有边界均可恢复；启动选择为完整基线或完整候选，不选择半写入镜像，rollback metadata 不回退。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-008`；统一入口运行 SDK 宿主测试聚合，实际断言位于 `$SDK_ROOT/platform/tests/components/upgrade/loader/host/test_loader_install.py`。
- **证据**：宿主报告、扫测边界总数、每个中断位置及恢复后的镜像/metadata 判定。

### TC-PROD-A01-OTA-009 — 真板：未确认候选回滚

- **验证要求**：`REQ-PROD-A01-OTA-004`
- **环境**：STM32F407ZG；release signed+encrypted Boot；UART2 应用 OTA，UART1 启动日志；候选应用在 app main 中不调用 `sdk_confirm_trial_boot()`。
- **前置条件**：当前已确认应用能从 UART1 识别版本；候选包版本不同于基线，rollback counter 高于设备已提交值；设备运行支持该候选安全策略的 Loader；profile 和本次运行均授权复位。
- **输入**：未确认试运行候选包，profile 的启动上限为 3。
- **步骤**：记录基线版本；UART2 安装候选包；在候选版本每次启动后复位，直至 Loader 在下一次 Boot entry 回滚；保存每次 UART1 日志。
- **预期结果**：候选至少完成规格规定的试启动次数，随后旧的已确认版本启动；旧版本不能低于已提交 rollback counter。不得把传输 ACK 当作安装或回滚通过证据。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-009 --execute --allow-reset`；候选包由本机 `packages.TC-PROD-A01-OTA-009` 配置。
- **证据**：每次复位的 UART1 原始日志、UART2 transfer 日志、基线/候选/回滚版本、候选包 SHA-256、run ID 和阶段结果。该用例不做 OTP provisioning。

### TC-PROD-A01-OTA-010 — 宿主：确认试运行镜像

- **验证要求**：`REQ-PROD-A01-OTA-004`
- **环境**：宿主机；生产 Loader C 路径、真实应用 `sdk_confirm_trial_boot()` 和受控 Flash/metadata 模型。
- **前置条件**：受控 Flash 中已有已确认基线；候选包有效且 rollback counter 高于基线已提交值。
- **输入**：有效加密签名候选包，rollback counter 高于已确认基线。
- **步骤**：经 Loader 安装候选并进入 `TRY_BOOT`；记录 reset 次数和待提交/已提交 counter；调用 `sdk_confirm_trial_boot()` 两次；重新读取 metadata 并校验启动门禁。
- **预期结果**：首次确认提交 candidate counter、清除 pending 状态并设为 `CONFIRMED`；第二次确认幂等；确认调用不增加 reset 次数；候选镜像仍可通过启动门禁。
- **自动化入口**：统一宿主入口运行 `TC-PROD-A01-OTA-010`；测试把生产 `client.c` 与 Loader/metadata C 路径一起编译。
- **证据**：CrapCheck host report、候选包 SHA-256、确认前后 metadata、reset 计数和启动门禁结果。证据范围是受控宿主模型。

### TC-PROD-A01-OTA-011 — 真板：拒绝损坏负载

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 release 应用可从 UART1 识别；板上 release keystore 和本机匹配密钥可用；本次运行授权复位。
- **输入**：在有效加密签名包的 payload 中修改字节而未重新生成匹配签名的包。
- **步骤**：采集 UART1 基线；绕过主机包预检后经 UART2 发送损坏包；记录 Loader 拒绝；复位并采集 UART1。
- **预期结果**：Loader 拒绝损坏包；复位后仍启动测试前的基线应用。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-011 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、损坏包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和恢复版本。

### TC-PROD-A01-OTA-012 — 真板：拒绝错误产品身份

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 release 应用可从 UART1 识别；板上 release keystore 可用；本次运行授权复位。
- **输入**：使用其他 product ID 构造的加密签名包。
- **步骤**：采集 UART1 基线；绕过主机包预检后经 UART2 发送包；记录 Loader 拒绝；复位并采集 UART1。
- **预期结果**：Loader 拒绝产品身份不匹配的包；复位后基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-012 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、错误身份包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和恢复版本。

### TC-PROD-A01-OTA-013 — 真板：release 拒绝无效签名

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 release 应用可从 UART1 识别；OTP 公钥/AES key 与测试签名密钥匹配；本次运行授权复位。
- **输入**：payload 和 AES 加密有效、ECDSA 签名被篡改的包。
- **步骤**：采集基线；绕过主机包预检后经 UART2 发送包；确认 Loader 拒绝；复位并检查 UART1 基线版本。
- **预期结果**：签名校验失败，包未安装；基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-013 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、UART1/UART2 原始日志、签名拒绝结果和基线版本。

### TC-PROD-A01-OTA-014 — 真板：release 拒绝错误 AES 密钥

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 release 应用可从 UART1 识别；设备 keystore 与正确测试签名密钥匹配；本次运行授权复位。
- **输入**：使用错误 AES key 加密、但由匹配签名私钥签名的包。
- **步骤**：采集基线；绕过主机包预检后经 UART2 发送包；确认 Loader 拒绝；复位并检查 UART1 基线版本。
- **预期结果**：解密或完整性校验失败，包未安装；基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-014 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和基线版本。

### TC-PROD-A01-OTA-015 — 真板：release 拒绝仅签名包

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 release 应用可从 UART1 识别；本次运行授权复位。
- **输入**：含有效 ECDSA P-256 签名但未加密的包。
- **步骤**：采集基线；绕过主机包预检后经 UART2 发送包；确认 Loader 拒绝；复位并检查 UART1 基线版本。
- **预期结果**：release Boot 拒绝仅签名包；基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-015 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和基线版本。

### TC-PROD-A01-OTA-016 — 真板：release 拒绝仅加密包

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 release 应用可从 UART1 识别；本次运行授权复位。
- **输入**：使用正确 AES key 加密但没有 ECDSA P-256 签名的包。
- **步骤**：采集基线；绕过主机包预检后经 UART2 发送包；确认 Loader 拒绝；复位并检查 UART1 基线版本。
- **预期结果**：release Boot 拒绝仅加密包；基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-016 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和基线版本。

### TC-PROD-A01-OTA-017 — 真板：release 加密签名包升级

- **验证要求**：`REQ-PROD-A01-OTA-001`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前已确认应用版本不同于目标 0.1.5；OTP 公钥/AES key 与测试密钥匹配；本次运行授权复位。
- **输入**：目标版本 0.1.5、rollback counter 高于已提交值的有效 AES-128-CTR + ECDSA P-256 包。
- **步骤**：采集基线；经 UART2 发送并安装包；捕获候选启动和确认日志；再显式复位并采集 UART1。
- **预期结果**：Loader 安装包；应用确认候选；复位后仍启动 0.1.5，且目标版本不同于基线并匹配包声明。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-017 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、基线/目标版本、UART1/UART2 原始日志、确认日志和 Boot 构建标识。

### TC-PROD-A01-OTA-018 — 真板：debug 拒绝低 rollback counter

- **验证要求**：`REQ-PROD-A01-OTA-004`
- **环境**：STM32F407ZG 参考板；debug unsigned Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前已确认应用可从 UART1 识别；设备已提交 counter 高于输入包 counter；运行与 profile 均授权复位。
- **输入**：明文无签名但 rollback counter 低于设备已提交值的包。
- **步骤**：采集基线；经 UART2 发送低 counter 包；确认 Loader 拒绝；复位并检查 UART1。若意外安装，执行器尝试用 TC-PROD-A01-OTA-002 恢复包恢复。
- **预期结果**：Loader 拒绝低 counter 包；基线应用仍启动，counter 不下降。若意外接受，本用例判失败并记录恢复结果。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-018 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、输入/恢复包 SHA-256、Loader outcome、UART 日志、基线和恢复版本。

### TC-PROD-A01-OTA-019 — 真板：UART2 传输中断后恢复

- **验证要求**：`REQ-PROD-A01-OTA-005`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前已确认应用可从 UART1 识别版本；release Boot 与 keystore 可用；profile 指定在数据块 100 ACK 后中止发送；运行显式授权 reset。
- **输入**：有效加密签名包；发送到数据块 100 ACK 后中断传输。
- **步骤**：采集当前基线；经 UART2 进入 Loader 并发送有效包前 101 个数据块；host 在收到块 100 ACK 后关闭传输，不发送完成校验/安装命令；使用 mcu-tracer 执行授权复位并采集 UART1。
- **预期结果**：serial-upgrade 证据为 `status=interrupted`、`installed=false`；复位后旧的已确认基线版本启动。该用例验证 UART 传输中断后的恢复，不替代真实掉电。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py run --case-id TC-PROD-A01-OTA-019 --execute --allow-reset`；profile 的中断块号固定为 100，传输工具仅收到该块 ACK 后停止。
- **证据**：基线/恢复版本、包 SHA-256、块总数、中断块号、UART2 原始收发日志、Loader 启动日志、复位及阶段结果。

### TC-PROD-A01-OTA-020 — 真板：release 拒绝低 rollback counter

- **验证要求**：`REQ-PROD-A01-OTA-004`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前已确认应用可从 UART1 识别；OTP keystore 匹配；设备已提交 counter 高于输入包 counter；运行与 profile 均授权复位。
- **输入**：签名和加密均有效、rollback counter 低于设备已提交值的包。
- **步骤**：采集基线；绕过主机预检后经 UART2 发送低 counter 包；确认 Loader 拒绝；复位并检查 UART1。若意外安装，执行器尝试用 TC-PROD-A01-OTA-017 恢复包恢复。
- **预期结果**：Loader 拒绝低 counter 包；基线应用仍启动，counter 不下降。若意外接受，本用例判失败并记录恢复结果。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-020 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、输入/恢复包 SHA-256、Loader outcome、UART 日志、基线和恢复版本。

### TC-PROD-A01-OTA-021 — 真板：debug 拒绝仅签名包

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；debug unsigned Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 debug 应用可从 UART1 识别；测试包使用仓库测试密钥；运行与 profile 均授权复位。
- **输入**：含有效 ECDSA P-256 签名但未加密的包。
- **步骤**：采集基线；绕过主机包预检后经 UART2 发送包；确认 Loader 拒绝；复位并检查 UART1 基线版本。
- **预期结果**：debug Boot 拒绝仅签名包；基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-021 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和基线版本。

### TC-PROD-A01-OTA-022 — 真板：debug 拒绝仅加密包

- **验证要求**：`REQ-PROD-A01-OTA-002`
- **环境**：STM32F407ZG 参考板；debug unsigned Boot；UART2 升级、UART1 启动日志。
- **前置条件**：当前 debug 应用可从 UART1 识别；测试包使用仓库测试密钥；运行与 profile 均授权复位。
- **输入**：使用仓库 AES 测试 key 加密但没有 ECDSA P-256 签名的包。
- **步骤**：采集基线；绕过主机包预检后经 UART2 发送包；确认 Loader 拒绝；复位并检查 UART1 基线版本。
- **预期结果**：debug Boot 拒绝仅加密包；基线应用仍启动。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py --product-root "$PRODUCT_ROOT" run --case-id TC-PROD-A01-OTA-022 --execute --allow-reset`；板级场景由 `tests/scripts/a01-matrix/application-ota/case.py` 执行。
- **证据**：板级 run manifest、包 SHA-256、UART1/UART2 原始日志、Loader 拒绝结果和基线版本。

### TC-PROD-A01-OTA-023 — 真板：10 次冷启动 Boot 验签耗时

- **验证要求**：`REQ-PROD-A01-OTA-006`
- **环境**：STM32F407ZG 参考板；release signed+encrypted Boot；UART1 启动日志；当前应用与 Boot 不变。
- **前置条件**：逻辑板卡与 release Boot profile 匹配且 keystore 已 provision；本机串口/J-Link 可用；运行显式授权 10 次 reset。
- **输入**：当前已安装的有效加密签名应用；不发送 OTA 包。
- **步骤**：顺序执行 10 次 `auto-verify` reset；每次捕获 UART1 的 `secure boot verify timing` 和 `application image is valid; jumping to application` 日志，解析 cycles、HCLK、结果码、应用版本及 mcu-tracer 命令耗时。
- **预期结果**：10 次都成功验签并各有一个 handoff；报告 cycles/HCLK 换算的验签耗时 min/median/max，以及每次原始值。此用例不把 J-Link 命令耗时当作 NRST 到 handoff 时间。
- **自动化入口**：`python3 $SDK_ROOT/platform/scripts/testing/test.py run --case-id TC-PROD-A01-OTA-023 --execute --allow-reset`。
- **证据**：10 份原始 UART/J-Link 日志、版本/HCLK、验签 cycles 和汇总统计。NRST 到 UART handoff 的精确时间戳仍需外部示波器/逻辑分析仪，不由本用例推算。

## 全量覆盖矩阵

以下矩阵把 BMIMAGE v3 规格拆成可判定的测试项。宿主 `TC-PROD-A01-OTA-001`、`003`、`005`–`008`、`010` 由生产 Loader/应用确认宿主测试执行；每个子项在该测试日志中以独立 `subTest` 名称记录。`TC-PROD-A01-OTA-002/004/009` 是现有板级执行器支持的有效包、截断包和未确认试启动回滚路径。只有登记在 `tests/catalog.json` 的用例才是统一入口可执行用例；标为“待补自动化”的项目不能用宿主结果替代板级验收。

### 包格式、策略和 Loader 安装

| 用例/输入 | 运行方式 | 关键检查与通过条件 |
| --- | --- | --- |
| 明文无签名；debug 与 release 两种 Loader 策略 | 宿主 `TC-PROD-A01-OTA-005` | debug 只接受明文无签名；release 拒绝该包。 |
| 仅签名、仅加密、加密加签名 | 宿主 `TC-PROD-A01-OTA-005` | 两种混合安全模式均拒绝；release 接受加密加签名，且解密 payload 与目标镜像逐字节一致。 |
| 错误 AES key、损坏签名、非匹配公钥、负载哈希被改、截断包、错误 product ID | 宿主 `TC-PROD-A01-OTA-001`、`TC-PROD-A01-OTA-003`、`TC-PROD-A01-OTA-006` | Loader 拒绝，候选应用不激活，基线镜像和已确认元数据保持有效。 |
| 有效包 rollback counter 大于已确认值；低于已确认值 | 宿主 `TC-PROD-A01-OTA-007` | 新 counter 随候选进入待确认状态；旧 counter 包拒绝；试启动回滚后原已提交 counter 保持权威。 |
| 非零保留字节、未知/重复 TLV、尾随 TLV 字节、零 IV、非法应用向量 | 宿主 `TC-PROD-A01-OTA-001` | 全部拒绝；启动门禁继续接受原基线而不接受候选。 |
| Flash/元数据每个写擦操作边界断电 | 宿主 `TC-PROD-A01-OTA-008` | 对 harness 观测到的每个边界注入中断；恢复后只能选择完整旧镜像或完整候选镜像，且 rollback metadata 不回退。当前运行报告应记录实际扫过的边界数。 |

### 确认、试启动与恢复

| 用例 | 运行方式 | 关键检查与通过条件 |
| --- | --- | --- |
| 候选应用确认 | 宿主 `TC-PROD-A01-OTA-010` + 真板 `TC-PROD-A01-OTA-002` | 宿主断言 counter 提交、pending 清除、幂等、无 reset 并通过启动门禁；真板检查确认日志及后续 Boot reset 后候选仍启动。板级 uptime/reset count 无变化尚缺直接观测。 |
| 未确认候选启动次数边界 | 宿主 `TC-PROD-A01-OTA-007` + 真板 `TC-PROD-A01-OTA-009` | 前三次 Boot handoff 允许候选启动；随后 Boot entry 恢复旧应用；旧应用可启动，原 committed rollback counter 仍有效。真板用不调用确认 API 的候选应用，逐次复位并记录 UART1 版本。 |
| 安装期间复位/掉电恢复 | 宿主 `TC-PROD-A01-OTA-008`；真板 `TC-PROD-A01-OTA-019` | 宿主扫测每个 Flash/metadata 写擦边界；真板在 UART2 收包后段中断并复位，检查基线仍启动。真实电源切断边界仍需可控电源设备验证。 |
| 冷启动验签与 handoff | 真板 `TC-PROD-A01-OTA-023` | 自动采集 10 次 DWT verification cycles/HCLK 和 handoff，汇总 min/median/max；NRST 到 handoff 墙钟时间待外部观察通道采集，不设通过阈值。 |

### UART 板级验收

| 测试项 | 包/动作 | 通过条件和证据 |
| --- | --- | --- |
| `TC-PROD-A01-OTA-002` | 已知基线 → UART2 发送有效包 → reset | 基线版本由本次 UART1 日志读取；目标版本必须与基线不同，并精确等于包声明版本。记录 Loader 日志、UART1/UART2 原始日志、包哈希、目标身份和 app/boot 构建标识。 |
| `TC-PROD-A01-OTA-004` | 已知基线 → UART2 发送截断包 → reset | UART 日志明确显示 Loader 拒绝；重启后仍打印本次记录的基线版本。 |
| 安全拒绝用例 | `TC-011`–`TC-016`、`TC-018`、`TC-020`–`TC-022` | 每个包分别走真实 UART2 Loader 校验；失败必须可观察，reset 后原基线仍启动。`TC-013`–`TC-016`、`TC-020` 依赖 release Boot 与本机密钥配置。 |
| 两类策略各自有效升级 | debug `TC-002`；release `TC-017` | 都必须走 UART2 并在 UART1 启动日志中确认包目标版本。当前测试板使用仓库 fixture 密钥进行 release 验证；fixture OTP 只用于专用测试板，不能用于生产设备。本机验签公钥、AES key 和 release 包位于 ignored 的 `$SDK_ROOT/output/local/hardware/local.json`。 |

### 证据要求与边界

- 每次宿主运行保存完整 unittest/CrapCheck 报告、Loader 日志、Case ID、运行 ID、输入包与 payload SHA-256、基线/目标版本和写擦边界扫测数量。CrapCheck findings 与 workflow errors 分开记录。
- 每次板级运行记录 Case ID、run ID、产品/板卡/MCU、app 与 boot 构建标识、包类型和 SHA-256、运行时采集的基线版本、目标版本、UART1/UART2 原始日志、Loader outcome 和执行阶段结果。
- 板级有效升级必须在开始时读取当前基线版本；不能将固定旧版本作为唯一前置条件。目标版本必须与现场基线不同，并与包声明和重启后 UART1 输出完全一致。
- 全量板测前需准备不同目标版本的有效包，并为 release 安全模式确认设备 keystore 状态及本机密钥配置。生产 OTP provisioning 是制造动作，不属于本测试自动化步骤。
- PTY、包格式校验、宿主 Loader 和宿主中断注入分别证明客户端协议、包解析、Loader C 行为和模型恢复；任何一种都不能代替 UART2 真板安装、复位和 UART1 目标版本证据。
