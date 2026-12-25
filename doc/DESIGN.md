# gb-core 设计说明

`gb-core` 是 GB/T 46456 第 1 部分（局域网接入要求）设备端协议栈的 C99 实现。它把协议编解码、密码学、物模型、传输、安全会话与设备端服务编排放在一个不依赖操作系统（OS 仅通过平台适配层访问）的静态/共享库中，供桌面示例、嵌入式固件与测试工程复用。

## 分层结构

```
应用 / 示例设备（samples/）
  ├─ 手写设备行为（product_impl.c / main.c）
  ├─ 生成产品代码（gen/device/c/* + TinySpec）
  ├─ gbdevice（gb_device_*）    生成设备入口：对接 TinySpec 属性/动作/事件
  └─ gb_server_*                设备端业务与协议编排
       ├─ gb_session_*          安全会话帧封装（明文 / 加密）
       ├─ gb_reliable_*         可靠传输状态机（每对端一份）
       ├─ gb_platform_*         随机数 / 时间 / 睡眠（可替换）
       └─ gb_model / gb_qr / gb_crypto / gb_codec
可选：
  gbudp                          POSIX / Winsock2 UDP socket 适配器
```

公开头文件位于 `include/gbcore/`，实现位于 `src/`：

| 模块 | 文件 | 职责 |
| --- | --- | --- |
| 编解码 | `src/codec/gb_codec.c` | 字节序读写、变长长度、TLV / 嵌套 TLV / TLV8、属性值线上编解码、CBOR 值编码/解码、字节与 base64url 辅助、E.1.7 口令 |
| 密码学 | `src/crypto/` | SHA-256 / HMAC / HKDF / PBKDF2、AES-128-CCM、P-256 点运算 / ECDH / ECDSA、SPAKE2+、设备凭据与证书链 |
| 物模型 | `src/model/gb_model.c` | 设备类型 URN 解析、物模型定义与运行时实例、访问与约束校验、CBOR 物模型编码 |
| 配网二维码 | `src/qr/gb_qr.c` | 附录 E.1 载荷、`m` 厂商扩展、CRC16/IH、旧格式兼容解析 |
| 传输层 | `src/transport/gb_transport.c` | 传输帧编解码、可靠传输（同步、分片、ACK、重传、重组）、不可靠帧透传 |
| 安全会话 | `src/transport/gb_session.c` | 明文帧编解码、加密帧信封、MsgHeader 混淆、AES-CCM、Nonce/AAD、重放检查 |
| 设备端编排 | `src/stack/` | 对端管理、数据报分发、关联、会话、ACL、心跳、产品信息、本地模型、业务读写/动作/上报 |
| 设备集成 | `src/device/gb_device.c` | 生成设备入口：将 `gb_server` 属性钩子/动作/事件与 TinySpec 生成产品代码相互转换 |
| 平台适配 | `src/platform/gb_platform.c` | macOS / Linux / Windows / ESP-IDF / 用户自定义钩子 |
| UDP 适配 | `src/platform/gb_udp.c` | 可选 socket 收发与本地 IPv4 探测 |

## 物模型

物模型在运行时以 C 静态结构体表示（`gb_model_def` → `gb_service_def` → `gb_property_def` / `gb_action_def` / `gb_event_def`）。这些结构由 `model.json` 经生成脚本产生，供 `gb_device` 与本地模型编码使用，设备应用不手写：

- 属性支持 bool、uint8/16/32、int8/16/32、scaled16/32、string、bitmask8/16、uint8[]，并可附带 value-list、value-range（min/max/可选 step）、单位、缩放系数、最大长度。
- 运行时实例 `gb_model_instance` 保存每个属性的当前 `gb_value`；`gb_model_instance_init` 生成默认值，`gb_model_set_property_value` 做严格校验。
- `gb_model_decode_wire_strict` 校验线上长度、字符串 UTF-8 与最大长度、数值/位图/枚举约束，返回业务反馈码（2 格式错误、10 越界）。
- 本地模型响应由 `gb_model_encode_cbor` 生成：数字字符串 key 编为 CBOR 无符号整数，排序时数字 key（升序）在文本 key（`strcmp`）之前。
- 设备类型 URN 形如 `urn:gb-t-46456:device:<slug>:<codeHex>:...`，用于推导 category / modelID，`gb_server_config_init_from_model()` 可自动填充配置。

### JSON 物模型、gb-device-generator 与设备集成

设备功能定义保存在 `samples/<name>/model.json`，由 `tools/generate_samples.py`（通过仓库根目录的 `./gen.sh` / `gen.bat` 调用）生成两类产物：

1. **TinySpec 产品代码**（`gen/device/c/`）：脚本直接对原始 `model.json` 运行 `gb-device-generator --role=device --lang=c`，无需清理或映射模型。生成器原生支持 GB 物模型格式与扩展：`scaled16/32` 生成 `FORMAT_SCALED16/32` 并调用 `Property_SetScale()`，`bitmask8/16` 生成 `FORMAT_BITMASK8/16` 与位图值列表，`uint8_array` 按 GB 数组格式处理，`timed-write`、`argument`、`scene` 分别映射为 `ACCESS_TIMED_WRITE`、`ACCESS_ARGUMENT`、`ACCESS_SCENE`，动作/事件参数按属性 piid 映射。生成结果包含 `product/ProductCreate.h`（`Product *Product_Create(const char *serialNumber)`）、各服务/属性/动作处理器、`impl/product_impl.h`（属性 getter/setter 与动作函数声明），以及必要时生成的 `impl/event_occurred.h/.c`、`impl/action_results.h/.c` 与 `impl/combination_values.h/.c`。
2. **完整 GB 物模型表**（`gen/gb_model.c/.h`）：从同一个 `model.json` 生成，保留 GB 侧全部元数据（格式、访问位、缩放系数、范围/步长、值列表、单位、动作输入/输出参数与事件参数），由 `gb_device_create()` 传给 `gb_server`；两层模型对格式与访问语义的描述保持一致。

`gbdevice` 提供统一设备入口并在两层模型之间转换，不依赖 `gbudp`：

- **创建**：设备集成唯一入口是 `gb_device_create(config, model, factory, server_user, send)`。它先用 `gb_server_create()` 创建 GB server，再在内部绑定生成产品：从 `gb_server` 取配置与物模型，把 DID（11 字节转 22 位十六进制）传给生成工厂，填充生成产品的 `config.did/serialNumber/type`，设置 TinySpec 发送回调，并安装 `gb_server` 的属性 getter/setter 钩子；随后遍历物模型中的全部动作自动注册动作处理器（受 `GB_SERVER_MAX_ACTION_HANDLERS` 上限约束，失败时回滚）。`gb_device` 拥有该 server，应用用 `gb_device_server()` 取得指针；`gb_device_destroy()` 一并释放设备、生成产品与 server。
- **属性读**：getter 钩子构造 `PropertyOperation`，调用 TinySpec `Product_TryReadProperties`（触发生成的 `onGet` 与生成属性定义的范围/类型校验），把返回的 JSON 值转换为 `gb_value`；失败返回 `NULL` 让服务端回退到模型存储值。
- **属性写**：setter 钩子把 `gb_value` 转为 JSON，调用 `Product_TryWriteProperties`（触发生成的 `onSet` 修改应用状态），将 TinySpec `iot_status` 映射为 GB 反馈码（不可写、值非法/越界、属性不存在等）。本地 `gb_server_set_property()` 不经过 setter，与 `gb_server` 原有约定一致。
- **动作**：动作处理器按物模型动作入参/出参的 property URN 找到对应属性，以其 iid 作为 TinySpec 动作 piid 组装 `ActionOperation`，调用 `Product_TryInvokeAction`（触发生成的 `onInvoke`），再把出参 JSON 转回 `gb_value` 并映射状态码。当前生成代码的动作 `onInvoke` 只会返回 `IOT_STATUS_COMPLETED`，入参合法性与反馈主要由 GB 侧校验保证。
- **TinySpec → GB**：设备接管 TinySpec 发送回调；`properties-changed` IQ 被解析为属性 id 与值，写入 `gb_server` 模型并按自动上报设置推送；`event-occurred` 消息按 eid 找到物模型事件，按事件参数的 property URN 匹配 TinySpec `arguments` 中的 `piid/values`，再调用 `gb_server_emit_event()`。
- **应用辅助**：`gb_device_sync_properties()` 在应用初始化后逐个读取可读属性并写入 GB 模型（不触发上报）；`gb_device_notify_property()` 校验属性存在且具备 notify 访问后，重新通过生成 getter 取值并调用 TinySpec `Product_ChangePropertyValue()`，由上述发送回调回写模型并上报。生成的事件函数（如 `event_3_1_overheat_protection()`）直接以 `gb_device_product()` 作为 `Product *` 调用即可进入同一事件转发路径。

注意：设备集成统一只走“生成设备代码 + `gbdevice`”这一条路径。底层 `gbcore` 库不直接依赖 TinySpec；`gbdevice` 目标链接 `tinyspec::tinyspec`，其 CMake 导出配置会 `find_dependency(tinyspec 1.4)`。应用不直接调用 `gb_server_create()`、属性钩子、动作注册或 `gb_model_*`，这些底层接口仅供 gbdevice 内部与协议测试使用。

## 传输层与安全会话

### 可靠传输（`gb_reliable_transport`）

- 每个对端一份状态机，配置项：MSS（默认 1400）、发送窗口（4）、接收缓冲（8192）、初始/最大 RTO、最大重传次数、同步超时、延迟 ACK、重组超时。
- 同步握手：请求方发 SyncRequest；响应方在 SyncResponse 中回传自己的 4 字节随机数、窗口、`max_rx_buf` 与同步 nonce；请求方在 SyncConfirm 中必须回显响应方的随机数。同步完成后才允许可靠发送。
- 发送消息按 MSS 分片为 START / MIDDLE / END_OR_SINGLE（单帧用 END_OR_SINGLE），维护未确认队列、发送窗口、RTO 指数退避与最大重传，收到 ACK 后推进窗口。
- 接收侧支持乱序缓存、重复帧丢弃、累计 ACK、延迟 ACK 定时器与重组超时；不可靠帧（DATA / 握手帧）直接透传。
- 所有定时逻辑由显式 `now_ms` 驱动（`gb_reliable_tick`），不依赖后台线程。

### 安全会话（`gb_session_*`）

- 明文帧用于关联 / 会话建立，带 SrcDID / DstDID 可选标志。
- 加密帧外层：`SessionFlag(1) | SessionID(2 LE) | 混淆后的 MsgHeader | 密文 + MIC(8)`；`gb_session_cipher_init` 由会话密钥派生混淆密钥（HKDF info `"obfuscation"`）。
- Nonce（12 字节）：`Direction(1) || SessionFlag(1) || 对端 SessionID(2 LE) || MsgID(4 LE) || 0x00[4]`；AAD 为存在的 SrcDID / DstDID 拼接。
- `gb_session_open` 完成去混淆、MIC 校验与基础字段检查；上层服务在此基础上检查 `msg_id > rx_msg_id` 防重放。

## 设备端服务（`gb_server`）

`gb_server_create()` 传入配置、物模型与发送回调。配置包含设备名、DID、类别/品牌/描述码、modelID、静态/动态口令、PAKE salt/iterations、关联窗口、ACL 上限、能力位、心跳周期、是否自动上报属性变化、是否支持定时校验以及可选凭据。`gb_server_config_init()` 与 `gb_server_config_init_from_model()` 提供默认值。

数据路径：

1. 应用调用 `gb_server_handle_datagram()` 传入原始 UDP 报文与来源 `gb_peer`。
2. `gb_server` 为每个对端维护 `gb_peer_context`（可靠传输 + 会话状态 + 模型传输任务）。
3. 传输层解出的消息进入明文或加密会话分发：明文处理产品信息、本地模型与配置关联；加密帧在验证会话与 MsgID 后处理业务与 ACL。
4. 业务处理产生的响应通过会话层封装，再经可靠传输发送，最终由应用的 `gb_server_send_fn` 发出。
5. 应用周期性调用 `gb_server_tick(server, now_ms)` 推进同步重传、延迟 ACK、心跳、关联窗口、失败计数解锁与定时校验等定时器。

服务状态主要包括：

- **配置关联**（`gb_server_association.c`）：关联窗口（默认初始打开 600 s）、失败次数限制、PBKDFParamReq/Resp、Pake1/2/3/Result、AttestReq/Resp、ProvisionConfig/Result。支持静态口令、动态 PIN 与 No-OOB；口令来源必须与设备能力匹配。成功关联后解析 Provision TLV8（DID、UTC、UnitID、UnitName），派生 LTK，写入 ACL，并关闭配置关联窗口。
- **凭据与 Attestation**：`config.credentials` 非空时，用 `gb_credentials_sign_attestation()` 对 `SHA256(nonce || attest_challenge)` 签名，按请求返回 64 字节签名及可选证书链（长度前缀链）；无凭据时返回 `GB_ASSOC_CERT_NOT_FOUND`。相同 AttestReq 重放返回缓存响应。
- **会话与 ACL**（`gb_server_session.c`）：SessionReq/Rsp/Finish/Close、LTK 查找、会话密钥派生、会话表上限；ACL 查询/删除/删除通知，删除最后一条记录触发恢复出厂设置并清空会话与状态。
- **产品信息 / 本地模型 / 业务**（`gb_server_business.c`）：明文或加密产品信息（加密需读权限）；本地模型按 `JobID | Offset` 分段返回，分段受对端 `max_rx_buf` 约束；属性读/写、定时写、动作调用/定时调用、属性上报与事件上报；定时写与定时动作按 `时间未同步(14) → Validtime 过期(12) → 不支持定时(13)` 顺序校验。
- **心跳与自动上报**：`heartbeat_enabled` 时按 `heartbeat_period` 发送心跳；`auto_report_changes` 时属性变化、事件向具备对应权限的会话推送。

### 业务 TLV 约定

- 业务 tag：2 字节 `CID<<8 | PID/AID/EID`，CID 在高字节；嵌套 tag 1 字节 PID。
- 变长长度：1 字节 `<0x80`；2 字节 `110xxxxx 10xxxxxx`；3 字节 `1110xxxx 10xxxxxx 10xxxxxx`。
- 成功项：`[tag2][varLen][value]`；失败项：`[tag2][0x00][feedback u16 LE]`（固定 5 字节）。同一响应中可混合成功项与失败项，因此不能直接用通用 TLV 解码器解析混合响应；`gb_server_encode_failure_tlv` 与 `gb_server_encode_business_tlv` 分别生成两类项。

### 配网二维码

`gb_qr_encode` / `gb_server_encode_qr` 输出附录 E.1 `gb=<base64url(表 E.1)>&m=v1.<厂商扩展>`。表 E.1 含 3 字节头（Version/Capability/RFU）、3 字节 VendorID（取自 DID 前 3 字节）、BrandID、ProductInfoQueryID、DescriptionCode、11 位 E.1.7 静态口令、可选 ManufacturerData 与 2 字节小端 CRC16/IH。`gb_qr_parse` 兼容独立载荷、HTTPS fragment、`gb://?...` 与旧版 `gb-t-46456://add?v=1|2`。

## 示例设备

每个示例目录包含：`model.json`（物模型源文件）、`gen/`（生成代码，含 `gb_model.c/.h` 与 TinySpec 产品代码）、`product_impl.c`（实现生成契约中的属性/动作函数并维护设备状态）与 `main.c`（装配 `gb_sample_model_<name>()`、`Product_Create`、`setup` 与 `tick`）。

`samples/common/gb_sample.c` 提供统一运行器：解析命令行、加载凭据 JSON、打开 UDP 端口，通过 `gb_device_create()` 一次性创建设备（`gb_server` + 生成产品代码），调用设备 `setup` 并 `gb_device_sync_properties()` 初始化模型值，打印设备信息，然后循环执行 `gb_udp_receive` → `gb_server_handle_datagram` → `gb_server_tick` → 设备 `tick(gb_device *, user, now_ms)`；退出时调用 `gb_device_destroy()` 同时释放 server。应用局部状态变化时调用 `gb_device_notify_property()`，生成的事件函数使用 `gb_device_product(device)` 发送。旧的手写模型表 `samples/common/gb_sample_models.c/.h` 已移除，统一使用 JSON 生成模型。

`samples/common/gb_sample.c` 把 `gb_qr_encode()` 生成的附录 E.1 payload 做 URL 编码后打印为网页链接（`QR link`），默认指向 `https://gb-t-46456.github.io/gb-core/qrcode.html?data=...`，可用 `--qr-url URL` 覆盖页面地址；交互式终端（非 `TERM=dumb`）输出 OSC 8 可点击链接。`site/qrcode.html` 与 `site/qrcode.js` 是纯静态页面，从 `?data=` 或 `#data=` 读取 payload，在浏览器本地生成 SVG 二维码：内置 QR Code Model 2 编码器采用字节模式、ECC M、版本 1~8、最多 152 字节、4 模块静区并自动选择掩码，不依赖第三方库或外部接口；缺少参数或数据过长时显示错误。`site/index.html` 是站点首页，提供 C 版本协议栈的实现介绍、架构说明、快速开始、集成与移植指南以及文档链接；`.github/workflows/pages.yml` 在 push 到 `main` 或手动触发时将 `site/` 部署到 GitHub Pages。这些网页仅用于项目介绍与示例配网辅助，不进入 `gbcore`/`gbdevice` 或嵌入式固件构建。

## 测试

- `tests/test_codec.c`：字节序、变长长度、TLV/TLV8/嵌套 TLV、属性值严格编解码、CBOR、QR 编解码与回环、物模型辅助函数。
- `tests/test_crypto.c`：SHA-256 / HMAC / HKDF / PBKDF2 已知向量、RFC 3610 AES-CCM、P-256 点与 ECDH、SPAKE2+、凭据解析与 Attestation 签名。
- `tests/test_transport.c`：传输帧编解码、可靠传输同步/分片/ACK/重传/重组、会话加密帧加解密与重放。
- `tests/test_stack.c`：用内存回环队列替代 UDP socket，驱动真实 `gb_server` 完成端到端流程与异常分支；模型描述故意放大配合较小的 `max_rx_buf` 以验证本地模型分段，同时保证足以容纳 Attestation 响应。
- `tests/test_device.c`：通过 `gb_device_create()` 将生成照明产品代码、`gbdevice` 与真实 `gb_server` 组合，验证初始属性同步、getter/setter 钩子、动作处理器与 `gb_device_notify_property()` 经 TinySpec 回写 GB 模型的链路，以及 gb_device 同时拥有并销毁 server。

测试可在 AddressSanitizer / UndefinedBehaviorSanitizer 下运行（`-DGB_ENABLE_SANITIZERS=ON`）。若工作区存在 `gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json`，CMake 会定义 `GB_TEST_CREDENTIALS_JSON`，栈测试自动启用证书链与签名验证分支。
