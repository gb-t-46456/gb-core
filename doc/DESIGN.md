# gb-core 设计说明

`gb-core` 是 GB/T 46456 第 1 部分（局域网接入要求）设备端协议栈的 C99 实现。它把基础工具、物模型对象框架、协议编解码、密码学、传输、安全会话与设备端服务编排放在一个不依赖操作系统（OS 仅通过平台适配层访问）的静态/共享库中，供桌面示例、嵌入式固件与测试工程复用。

仓库内所有源码均为本仓库自有代码（命名统一以 `gb_` / `Gb` 开头），不依赖外部子模块或第三方运行时。

## 分层结构

```
应用 / 示例设备（samples/）
  ├─ 手写设备行为（product_impl.c / main.c）
  ├─ 生成产品代码（gen/device/c/*：GbProduct 模型与处理器）
  ├─ gbdevice（gb_device_*）    生成设备入口：对接 GbProduct 属性/动作/事件
  └─ gb_server_*                设备端业务与协议编排
       ├─ gb_session_*          安全会话帧封装（明文 / 加密）
       ├─ gb_reliable_*         可靠传输状态机（每对端一份）
       ├─ gb_platform_*         随机数 / 时间 / 睡眠（可替换）
       └─ stack codec / qr / crypto / support runtime
可选：
  gbudp                          POSIX / Winsock2 UDP socket 适配器
  gb_mdns_service                mDNS 组播应答器（UDP 5353，_ISp / _ISo）
  stack mdns                     mDNS 通告描述与 DNS 报文编解码（纯 C99）
  stack ble                      8.1.2.1 BLE 广播载荷构造/解析（纯 C99，表 8-1-7）
```

源码按职责分为 `include/`（公开头文件）与 `src/`（实现），并统一按 base / model / stack 三层组织：

- `src/base/`：内置基础库，包含返回值、容器、JSON、字符串、缓冲区、日志与基础分配器。
- `src/model/`：物模型对象框架，以 `GbProduct` 树构造 Action / Property / Event 并承载协议元数据。
- `src/stack/`：GB/T 46456 协议实现（编解码、密码学、二维码、传输、会话、设备端服务、平台适配与设备入口）。

公开头文件统一位于 `include/gbcore/` 命名空间下，分别位于 `include/gbcore/base/`、`include/gbcore/model/` 与 `include/gbcore/stack/`，内部按小模块子目录组织并与 `src/` 一一对应（例如 `include/gbcore/base/json/` 对应 `src/base/json/`，`include/gbcore/stack/device/` 对应 `src/stack/device/`）；`gb_base.h` 与 `gb_model.h` 分别为 base 与 model 层的总头文件，位于对应模块根目录。设备入口头文件为 `<gbcore/stack/device/gb_device.h>`。

| 模块 | 文件 | 职责 |
| --- | --- | --- |
| 基础库 | `src/base/` | 返回值、列表/映射/队列、JSON 编解码、字符串/缓冲区、分配器与日志 |
| 物模型对象 | `src/model/device/`、`src/model/product/`、`src/model/operation/` | `GbProduct` / `GbService` / `GbProperty` / `GbAction` / `GbEvent` 构造、属性/动作/事件操作对象、值列表与值范围 |
| 物模型辅助 | `src/model/xid/` | 设备类型 URN 解析与 XID 编解码辅助 |
| 编解码 | `src/stack/codec/gb_codec.c` | 字节序读写、变长长度、TLV / 嵌套 TLV / TLV8、属性值线上编解码、CBOR 值编码/解码、字节与 base64url 辅助、E.1.7 口令 |
| 密码学 | `src/stack/crypto/` | SHA-256 / HMAC / HKDF / PBKDF2、AES-128-CCM、P-256 点运算 / ECDH / ECDSA、SPAKE2+、设备凭据与证书链 |
| 运行时模型视图 | `src/stack/support/gb_runtime.c` | 将 `GbProduct` 树扁平化为紧凑描述符，负责属性默认值、访问与约束校验、严格线上解码、CBOR 本地模型编码 |
| 配网二维码 | `src/stack/qr/gb_qr.c` | 附录 E.1 载荷、`m` 厂商扩展、CRC16/IH、旧格式兼容解析 |
| mDNS 通告 | `src/stack/mdns/gb_mdns.c` | 8.1.1.5 通告描述（`_ISp` / `_ISo` TXT、状态推导）与 DNS 查询应答、非请求通告、goodbye 报文编码 |
| BLE 广播 | `src/stack/ble/gb_ble.c` | 8.1.2.1 表 8-1-7 广播载荷构造/解析：Flags AD + Service Data 16-bit（0xFFF0），Version/DID/Brand/Category/Description/Capability 与可选 ProductInfoQueryID（bit10=1）或 ExtendData（≤4 字节），总长 27–31 字节 |
| 传输层 | `src/stack/transport/gb_transport.c` | 传输帧编解码、可靠传输（同步、分片、ACK、重传、重组）、不可靠帧透传 |
| 安全会话 | `src/stack/transport/gb_session.c` | 明文帧编解码、加密帧信封、MsgHeader 混淆、AES-CCM、Nonce/AAD、重放检查；MIC 长度可运行时配置（IP 8 字节 / 非 IP 4 字节） |
| 设备端编排 | `src/stack/server/` | 对端管理、UDP/BLE 帧分发、关联、会话、ACL、心跳、产品信息、本地模型、业务读写/动作/上报、NetConfig 配网（`gb_server_netconfig.c`）、IF-12 OTA（`gb_server_ota.c`） |
| 设备集成 | `src/stack/device/gb_device.c` | 生成设备入口：将 `gb_server` 属性钩子/动作/事件与生成的 `GbProduct` 产品代码相互转换 |
| 平台适配 | `src/stack/platform/gb_platform.c` | macOS / Linux / Windows / ESP-IDF / 用户自定义钩子 |
| UDP 适配 | `src/stack/platform/gb_udp.c` | 可选 socket 收发与本地 IPv4 探测 |
| mDNS 应答器 | `src/stack/platform/gb_mdns_service.c` | 可选 UDP 5353 组播应答、周期通告与 goodbye（随 `gbudp` 构建） |

## 物模型

物模型以 `GbProduct` 对象树为唯一来源：`GbProduct` 包含配置、服务列表与回调，`GbService` 包含属性/动作/事件，`GbProperty` 描述格式、访问权限、值列表、值范围、单位、缩放系数与最大长度，`GbAction` / `GbEvent` 通过属性 `iid` 引用参数定义。这些对象由 `model.json` 经 `gb-device-generator` 生成，设备应用不手写：

- 构造与设置 API：`GbProduct_New/Delete/SetTypeUrn/SetDescription`、`GbService_NewInstance/SetTypeUrn/SetDescription`、`GbProperty_NewInstance/SetTypeUrn/SetDescription/SetUnit/SetScale/MemberAdd`、`GbValueList_New/PutEx`、`GbValueRange_New`、`GbAction_NewInstance/InAdd/OutAdd`、`GbEvent_NewInstance/ArgumentAdd`。
- 属性支持 bool、uint8/16/32、int8/16/32、scaled16/32、string、bitmask8/16、uint8[]，并可附带 value-list、value-range（min/max/可选 step）、单位、缩放系数、最大长度。
- `src/stack/support/gb_runtime.c` 通过 `gb_runtime_model_build()` 把 `GbProduct` 扁平化为 `gb_runtime_model`（服务/属性/动作/事件描述符），供 `gb_server` 与本地模型编码使用；`gb_runtime_model_free()` 释放派生数据。`GbProduct` 本身仍是唯一模型源。
- 运行时存储 `gb_runtime_store` 保存每个属性的当前 `gb_value`；`gb_runtime_store_init()` 生成默认值，`gb_runtime_set_property_value()` 做严格校验。
- `gb_runtime_decode_wire_strict()` 校验线上长度、字符串 UTF-8 与最大长度、数值/位图/枚举约束，返回业务反馈码（2 格式错误、10 越界）。
- 本地模型响应由 `gb_runtime_encode_cbor()` 生成：数字字符串 key 编为 CBOR 无符号整数，排序时数字 key（升序）在文本 key（`strcmp`）之前。
- 设备类型 URN 形如 `urn:gb-t-46456:device:<slug>:<codeHex>:...`，`gb_server_config_init_from_product()` 从 `GbProduct` 的类型 URN 推导 category / modelID 并填充配置。

### JSON 物模型、gb-device-generator 与设备集成

设备功能定义保存在 `samples/<name>/model.json`，由 `tools/generate_samples.py`（通过仓库根目录的 `./gen.sh` / `gen.bat` 调用）运行 `gb-device-generator --role=device --lang=c` 生成 `samples/<name>/gen/device/c/`：

- `product/ProductCreate.h/.c`：产品工厂 `GbProduct *GbProduct_Create(const char *serialNumber)`。
- `product/definition/`：各服务、属性、动作的 `GbProduct` / `GbService` / `GbProperty` / `GbAction` 构造代码，保留完整 GB 元数据（类型 URN、描述、格式、访问位、缩放系数、范围/步长、值列表、单位、动作输入/输出参数与事件参数）以及 `GbAction` / `GbEvent` 参数定义。
- `product/handler/`：属性 `onGet` / `onSet` 与动作 `onInvoke` 处理器。
- `impl/product_impl.h`：开发者需要实现的属性 getter/setter 与动作函数声明；必要时生成 `impl/event_occurred.h/.c`、`impl/action_results.h/.c` 与 `impl/combination_values.h/.c`。

模型只生成这一份 `GbProduct` 树，不再生成独立的 `gb_model.c/.h` 描述表；协议元数据与生成契约保持一致。

`gbdevice` 提供统一设备入口，不依赖 `gbudp`：

- **创建**：设备集成唯一入口是 `gb_device_create(config, factory, server_user, send)`，其中 `factory` 为生成的 `GbProduct_Create`。它先用 `gb_server_create()` 创建 GB server（内部由 `GbProduct` 构建运行时模型），再把 DID（11 字节转 22 位十六进制）传给生成工厂，填充生成产品的 `config.did/serialNumber/type`，并安装 `gb_server` 的属性 getter/setter 钩子；随后遍历模型中的全部动作自动注册动作处理器（受 `GB_SERVER_MAX_ACTION_HANDLERS` 上限约束，失败时回滚）。`gb_device` 拥有该 server，应用用 `gb_device_server()` 取得指针；`gb_device_destroy()` 一并释放设备、生成产品与 server。
- **属性读**：getter 钩子构造 `GbPropertyOperation`，调用 `GbProduct_TryReadProperties()`（触发生成的 `onGet` 与属性定义的范围/类型校验），把返回的 JSON 值转换为 `gb_value`；失败返回 `NULL` 让服务端回退到模型存储值。
- **属性写**：setter 钩子把 `gb_value` 转为 JSON，调用 `GbProduct_TryWriteProperties()`（触发生成的 `onSet` 修改应用状态），将 `GbModel` 状态映射为 GB 反馈码（不可写、值非法/越界、属性不存在等）。本地 `gb_server_set_property()` 不经过 setter，与 `gb_server` 原有约定一致。
- **动作**：动作处理器按物模型动作入参/出参的 property URN 找到对应属性，以其 iid 作为动作参数 piid 组装 `GbActionOperation`，调用 `GbProduct_TryInvokeAction()`（触发生成的 `onInvoke`），再把出参 JSON 转回 `gb_value` 并映射状态码。
- **GbProduct → GB**：设备接管生成产品的发送回调；生成的 `properties-changed` 通知被解析为属性 id 与值，写入 `gb_server` 模型并按自动上报设置推送；`event-occurred` 消息按 eid 找到物模型事件，按事件参数的 property URN 匹配生成产品 `arguments` 中的 `piid/values`，再调用 `gb_server_emit_event()`。
- **应用辅助**：`gb_device_sync_properties()` 在应用初始化后逐个读取可读属性并写入 GB 模型（不触发上报）；`gb_device_notify_property()` 校验属性存在且具备 notify 访问后，重新通过生成 getter 取值并调用 `GbProduct_TryChangePropertyValue()`，由上述回调回写模型并上报。生成的事件函数（如 `event_3_1_overheat_protection()`）直接以 `gb_device_product()` 作为 `GbProduct *` 调用即可进入同一事件转发路径。

注意：设备集成统一只走“生成设备代码 + `gbdevice`”这一条路径。`gbcore` 与 `gbdevice` 只依赖本仓库 `src/base/`、`src/model/`、`src/stack/` 源码，不依赖外部库。应用不直接调用 `gb_server_create()`、属性钩子或动作注册，这些底层接口仅供 gbdevice 内部与协议测试使用。

## 传输层与安全会话

### 可靠传输（`gb_reliable_transport`）

- 每个对端一份状态机，配置项：MSS（默认 1400）、发送窗口（4）、接收缓冲（8192）、初始/最大 RTO、最大重传次数、同步超时、延迟 ACK、重组超时。
- 同步握手：请求方发 SyncRequest；响应方在 SyncResponse 中回传自己的 4 字节随机数、窗口、`max_rx_buf` 与同步 nonce；请求方在 SyncConfirm 中必须回显响应方的随机数。同步完成后才允许可靠发送。
- 发送消息按 MSS 分片为 START / MIDDLE / END_OR_SINGLE（单帧用 END_OR_SINGLE），维护未确认队列、发送窗口、RTO 指数退避与最大重传，收到 ACK 后推进窗口。
- 接收侧支持乱序缓存、重复帧丢弃、累计 ACK、延迟 ACK 定时器与重组超时；不可靠帧（DATA / 握手帧）直接透传。
- 所有定时逻辑由显式 `now_ms` 驱动（`gb_reliable_tick`），不依赖后台线程。

### 安全会话（`gb_session_*`）

- 明文帧用于关联 / 会话建立，带 SrcDID / DstDID 可选标志。
- 加密帧外层：`SessionFlag(1) | SessionID(2 LE) | 混淆后的 MsgHeader | 密文 + MIC`；`gb_session_cipher_init` 由会话密钥派生混淆密钥（HKDF info `"obfuscation"`）。MIC 默认 8 字节（IP 承载），`gb_session_cipher_set_mic_length(cipher, 4)` 用于 BLE/SLE/SLB 非 IP 承载（第 1 部分 §8.8.3.3）；服务端在会话建立时按 `gb_peer.bearer != GB_PEER_BEARER_IP` 自动应用。
- Nonce（12 字节）：`Direction(1) || SessionFlag(1) || 对端 SessionID(2 LE) || MsgID(4 LE) || 0x00[4]`；AAD 为存在的 SrcDID / DstDID 拼接。
- `gb_session_open` 完成去混淆、MIC 校验与基础字段检查；上层服务在此基础上检查 `msg_id > rx_msg_id` 防重放。

## 设备端服务（`gb_server`）

`gb_server_create()` 传入配置、`GbProduct` 与发送回调。配置包含设备名、DID、类别/品牌/描述码、modelID、静态/动态口令、PAKE salt/iterations、关联窗口、ACL 上限、能力位、心跳周期、是否自动上报属性变化、是否支持定时校验以及可选凭据。`gb_server_config_init()` 与 `gb_server_config_init_from_product()` 提供默认值，后者从生成产品的模型元数据（类型 URN）推导类别与型号信息。

数据路径：

1. 应用调用 `gb_server_handle_datagram()` 传入原始 UDP 报文与来源 `gb_peer`；BLE 承载调用 `gb_server_handle_ble_frame(server, conn_handle, att_mtu, data, len)` 传入 GATT 0xFFF2 写入的一条完整传输帧（对端 `bearer = GB_PEER_BEARER_BLE`，MSS 按 `max(att_mtu, 23) - 7` 动态更新），GATT 断开时调用 `gb_server_ble_disconnected(server, conn_handle)` 清理会话、半开会话/关联、缓存响应与对端上下文。
2. `gb_server` 为每个对端维护 `gb_peer_context`（可靠传输 + 会话状态 + 模型传输任务）。
3. 传输层解出的消息进入明文或加密会话分发：明文处理产品信息、本地模型与配置关联；加密帧在验证会话与 MsgID 后处理业务与 ACL。
4. 业务处理产生的响应通过会话层封装，再经可靠传输发送，最终由应用的 `gb_server_send_fn` 发出。
5. 应用周期性调用 `gb_server_tick(server, now_ms)` 推进同步重传、延迟 ACK、心跳、关联窗口、失败计数解锁与定时校验等定时器。

服务状态主要包括：

- **配置关联**（`gb_server_association.c`）：关联窗口（默认初始打开 600 s）、失败次数限制、PBKDFParamReq/Resp、Pake1/2/3/Result、AttestReq/Resp、ProvisionConfig/Result。支持静态口令、动态 PIN 与 No-OOB；口令来源必须与设备能力匹配。成功关联后解析 Provision TLV8（DID、UTC、UnitID、UnitName），派生 LTK，写入 ACL，并关闭配置关联窗口。
- **凭据与 Attestation**：`config.credentials` 非空时，用 `gb_credentials_sign_attestation()` 对 `SHA256(nonce || attest_challenge)` 签名，按请求返回 64 字节签名及可选证书链（长度前缀链）；无凭据时返回 `GB_ASSOC_CERT_NOT_FOUND`。相同 AttestReq 重放返回缓存响应。
- **会话与 ACL**（`gb_server_session.c`）：SessionReq/Rsp/Finish/Close、LTK 查找、会话密钥派生、会话表上限；ACL 查询/删除/删除通知，删除最后一条记录触发恢复出厂设置并清空会话与状态。
- **产品信息 / 本地模型 / 业务**（`gb_server_business.c`）：明文或加密产品信息（加密需读权限）；本地模型按 `JobID | Offset` 分段返回，分段受对端 `max_rx_buf` 约束；属性读/写、定时写、动作调用/定时调用、属性上报与事件上报；定时写与定时动作按 `时间未同步(14) → Validtime 过期(12) → 不支持定时(13)` 顺序校验。
- **NetConfig 配网**（`gb_server_netconfig.c`，第 1 部分 8.10）：仅处理非 IP 承载（BLE/SLE）且权限为 `GB_ACL_PERMISSION_ALL` 的会话内 `0x4F` 请求；解析 TLV8（`0x01` SSID、`0x02` Password、`0x03` Country、`0x04` BSSID、`0x05` Channel、`0x0F` VendorData），交 `gb_server_set_netconfig_callback()` 注册的回调执行连接；回复 `0x50` `{RetCode, StatusReport}`，`StatusReport = (RetCode == 0 && config.netconfig_status_report)`；成功后应用可调用 `gb_server_report_netconfig_result(server, status_code)` 向最近活跃的非 IP 加密会话发送 `0x51` `{StatusCode}`。畸形 TLV、无回调、权限不足或承载不符回 RetCode 11（标准表无独立参数错误码），且不调用回调。
- **IF-12 OTA**（`gb_server_ota.c`，第 1 部分 8.12）：实现**路径 A**（IP 执行单元由控制端下发升级命令，设备自行获取固件），协议细节见下文“OTA（IF-12）”。
- **心跳与自动上报**：`heartbeat_enabled` 时按 `heartbeat_period` 发送心跳；`auto_report_changes` 时属性变化、事件向具备对应权限的会话推送。

### OTA（IF-12，`gb_server_ota.c`）

第 1 部分 §8.12 的 IF-12 OTA：本仓库实现请求/应答与上报协议（**路径 A**，IP 执行单元），固件下载、校验、分区切换、重启与持久化由应用完成。操作码与返回码定义见 `<gbcore/stack/server/gb_server.h>`（`GB_OP_OTA_*`、`GB_OTA_*`、`GB_OTA_ERR_*`、`GB_OTA_HASH_ALG_*`、`GB_OTA_READY_*`、`GB_OTA_STATUS_*`）。

- **回调**（`gb_server_set_ota_callbacks(server, &ops, user)`）：`get_current_version` 写入当前版本（≤64 字节，用于 `0x64`）；`upgrade_request` 处理 `0x66`，入参 `job_id` 为服务端生成的非零任务号（仅在返回 `GB_OTA_SUCCESS` 且 `decision->upgrade_ready == GB_OTA_READY_NOW` 时生效），返回 `GB_OTA_SUCCESS` 或 `GB_OTA_ERR_*`，应快速返回、不得阻塞协议任务；`query_status` 返回最新/历史任务状态（无任务返回 false → `0x6E` RetCode 19）；`available_result` 在收到匹配 TxID 的 `0x63` 时触发。除 `0x66` 的 `upgrade_request` 外均可选；缺少 `get_current_version` 时 `0x64` 回 37，缺少 `upgrade_request` 时 `0x66` 回 37。
- **0x62 / 0x63（可用更新上报）**：`gb_server_ota_report_available(server, has_update, new_version, release_note)` 向所有活跃的 READ 会话发送 `0x62 | TxID | HasUpdate [| TLV8 0x01 NewVersion] [| TLV8 0x02 ReleaseNote]`，记录待确认 TxID；无读会话时返回 false 且**不缓存**。`has_update` 时 NewVersion 必须非空且 ≤64 字节，ReleaseNote ≤255 字节。控制端回 `0x63 | TxID | RetCode`，TxID 匹配才调用 `available_result(ret_code)`，不匹配忽略（DEBUG 日志）。
- **0x64 / 0x65（当前版本查询）**：需 READ 权限（否则 `0x65` RetCode 15 UNAUTHORIZED）；应答 `0x65 | TxID | RetCode [| TLV8 0x01 CurrentVersion]`；回调失败或返回空/超长版本回 37。
- **0x66 / 0x67（升级命令）**：需 CONTROL 权限（否则 `0x67` RetCode 15）。请求体为 TLV8：`0x01` Size（u32 LE，4 字节）、`0x02` Hash（必须 32 字节）、`0x03` HashAlg（1 字节，`SM3=1` / `SHA256=2`，其他返回 37）、`0x04` CurrentVersion（1–64 字节）、`0x05` NewVersion（1–64 字节）、`0x06` URL（8–255 字节，必须以 `https://` 开头，否则 11）、`0x07` ReleaseNote（≤255 字节）、`0x08` Extend（≤255 字节）。未知 tag 忽略；重复 tag、畸形 TLV8 或长度/类型非法回 11（`MISSING_PARAM`）。解析为 `gb_ota_upgrade_request` 后调用 `upgrade_request` 回调；`RetCode=0` 时 `0x67` 携带 `TLV8 0x01 UpgradeReady`（`0=NO` / `1=NOW` / `2=DELAY`），`READY_NOW` 附带 `0x02 JobID(u32 LE)`，`READY_DELAY` 附带 `0x03 Delay(u32 LE)`，`decision->reason` 非空时附带 `0x04 Reason`。`READY_NOW` 时服务端记录任务状态（`job_id`、`new_version`、`progress=0`）并清空上一次最终结果/待发标志。`0x67` 不携带 DID。
- **0x6C（进度/结果上报）**：`gb_server_ota_report_progress(server, progress)` 向活跃 READ 会话发送 `0x6C | Progress [| TLV8 0x02 JobID]`；`gb_server_ota_report_result(server, success, errno_code, new_version)` 发送最终 `0x6C`：成功时 `Progress=100`、附带 `UpgradeStatus=0`、`JobID` 与 `NewVersion`（NewVersion 必须非空，否则返回 false 且不上报）；失败时附带 `UpgradeStatus=1`、`Errno(u16 LE)`（以及 `JobID`）。两者都更新服务端任务状态；无读会话时分别缓存最新进度或最终结果（最终结果优先），在下一个 READ 会话建立时补发一次。
- **0x6D / 0x6E（任务状态查询）**：需 READ 权限（否则 15）。若有 `query_status` 回调则使用其返回值，否则使用服务端内部状态；无任务回 `0x6E` RetCode 19。应答 `0x6E | TxID | RetCode | DID(11) | Progress(1)`，成功时按状态附带 TLV8：`0x01 UpgradeStatus`、`0x02 JobID(u32 LE)`（有任务且非 0）、`0x03 Errno(u16 LE)`（失败且有 errno）、`0x04 NewVersion`（成功且非空）。
- **0x68 / 0x69、0x6A / 0x6B（路径 B/C）**：路径 A 设备不支持。无 TxID 守卫要求；CONTROL 会话回 `NOT_SUPPORTED(37)`，非 CONTROL 会话回 `UNAUTHORIZED(15)`；`0x69` 响应 `TxID | RetCode | DID(11) | 1 字节(0x01)`，`0x6B` 响应 `TxID | RetCode | DID(11) | Offset(0) | Length(0)`。
- **状态持久化**：`gb_server_ota_set_status(server, &status)` 在重启后恢复任务/最终结果状态（不发送报文，清空待发标志）；`gb_server_ota_get_status(server, &status)` 读取当前状态。持久化存储由应用负责（如 NVS）。
- 服务端会话表不保存 OTA 任务状态到磁盘；`gb_server` 只保证在会话与回调交互中维护协议一致的状态机。

### 业务 TLV 约定

- 业务 tag：2 字节 `CID<<8 | PID/AID/EID`，CID 在高字节；嵌套 tag 1 字节 PID。
- 变长长度：1 字节 `<0x80`；2 字节 `110xxxxx 10xxxxxx`；3 字节 `1110xxxx 10xxxxxx 10xxxxxx`。
- 成功项：`[tag2][varLen][value]`；失败项：`[tag2][0x00][feedback u16 LE]`（固定 5 字节）。同一响应中可混合成功项与失败项，因此不能直接用通用 TLV 解码器解析混合响应；`gb_server_encode_failure_tlv` 与 `gb_server_encode_business_tlv` 分别生成两类项。

### 配网二维码

`gb_qr_encode` / `gb_server_encode_qr` 输出附录 E.1 `gb=<base64url(表 E.1)>&m=v1.<厂商扩展>`。表 E.1 含 3 字节头（Version/Capability/RFU）、3 字节 VendorID（取自 DID 前 3 字节）、BrandID、ProductInfoQueryID、DescriptionCode、11 位 E.1.7 静态口令、可选 ManufacturerData 与 2 字节小端 CRC16/IH。`gb_qr_parse` 兼容独立载荷、HTTPS fragment、`gb://?...` 与旧版 `gb-t-46456://add?v=1|2`。

### mDNS 通告

第 1 部分 8.1.1.5 的发现/通告由纯 C99 报文层 `gb_mdns` 与可选 socket 应答器 `gb_mdns_service` 组成，状态与字段对齐 `gb-core-swift` 的 `GBDeviceServer.refreshAdvertisement()` 与 `GBMDNSAdvertisement`：

- **状态推导**：`gb_mdns_advertisement_from_server()` 读取 `gb_server` 快照：`acl_count > 0` → `GB_MDNS_KIND_ASSOCIATED`（`_ISo._udp`）；否则 `window_open` → `GB_MDNS_KIND_UNASSOCIATED`（`_ISp._udp`）；否则返回 false（`GB_MDNS_KIND_NONE`）。`gb_server` 不新增回调，由应用在状态变化（或每轮比较快照）时重新调用并交给应答器。
- **名字**：实例名 = DID 22 位小写十六进制；主机名 = DID 后 6 字节 12 位小写十六进制 + `.local`；服务类型 `_ISp._udp` / `_ISo._udp`，应答中拼成 `_ISp._udp.local` 等全名。
- **TXT**：按 RFC 6763 §6 长度前缀编码。`_ISp` 依次为 `Version`（`broadcast_version`）、`DeviceID`、`BrandID`、`CategoryID`、`DescriptionCode`、`Capability`（`config.capability`）、`ProductInfoQueryID`，以及非空时追加的 `ExtendData`（截断至 64 字符）；`_ISo` 依次为 `Version`、`Capability`（`config.associated_capability`）、`ProductInfoQueryID`、`ModelID`（小写 hex）、`HeartbeatPeriod`。
- **应答规则**：查询名比较不区分大小写，忽略 class 的 QU 位；拒绝 QR=1、非标准 opcode、QDCOUNT=0 与畸形/截断名称（压缩指针带循环与长度检查）。服务全名 PTR/ANY → PTR（answer）+ SRV/TXT/A（additional）；实例全名 SRV → SRV（+ TXT 若 ANY）+ A；TXT → TXT + A；主机名 A/ANY → A；`_services._dns-sd._udp.local` PTR/ANY → 服务类型 PTR（answer name = 元查询名）。输出报文 ID=0、flags `0x8400`（QR+AA），名称不压缩；PTR/META class 1，SRV/TXT/A class `0x8001`（cache-flush），TTL 120 秒；`ipv4` 全 0 时省略 A 记录。多个问题去重后合并应答；缓冲区不足返回 0。
- **通告与 goodbye**：`gb_mdns_encode_announcement()` 输出 PTR、SRV、TXT、A 四条 answer（TTL 120）；`gb_mdns_encode_goodbye()` 结构相同但 TTL=0。
- **socket 应答器**（`gbudp`，`GB_BUILD_UDP=OFF` 时不构建）：打开 UDP socket 并 `SO_REUSEADDR`（有 `SO_REUSEPORT` 时同时启用）绑定 5353，`IP_MULTICAST_TTL=255`、`IP_MULTICAST_LOOP=1`，用 `getifaddrs` 对全部 UP|MULTICAST IPv4 接口加入 224.0.0.251（枚举失败回退 `INADDR_ANY`），socket 设为非阻塞。`gb_mdns_service_advertise()` 在通告内容变化时先对旧通告发 goodbye，随后立即通告、1 秒后重发，并每 60 秒周期通告；`gb_mdns_service_poll()` 非阻塞排空最多 16 条查询并应答，再执行定时通告；`gb_mdns_service_stop()` 与 `gb_mdns_service_close()` 发送 goodbye。不处理 legacy unicast 与 IPv6 AAAA。

## 示例设备

每个示例目录包含：`model.json`（物模型源文件）、`gen/device/c/`（生成的 `GbProduct` 产品代码与处理器）、`product_impl.c`（实现生成契约中的属性/动作函数并维护设备状态）与 `main.c`（装配产品工厂 `GbProduct_Create`、`setup` 与 `tick`）。

`samples/common/gb_sample.c` 提供统一运行器：解析命令行、加载凭据 JSON、打开 UDP 端口；先创建临时产品实例并通过 `gb_server_config_init_from_product()` 读取模型元数据初始化配置，再通过 `gb_device_create()` 一次性创建设备（`gb_server` + 生成产品代码），调用设备 `setup` 并 `gb_device_sync_properties()` 初始化模型值，打开可选 mDNS 应答器并发布当前通告，打印设备信息，然后循环执行 `gb_udp_receive` → `gb_server_handle_datagram` → `gb_server_tick` → 设备 `tick(gb_device *, user, now_ms)` → mDNS 状态刷新与 `gb_mdns_service_poll`；退出时先 `gb_mdns_service_close()` 发送 goodbye，再调用 `gb_device_destroy()` 同时释放 server。应用局部状态变化时调用 `gb_device_notify_property()`，生成的事件函数使用 `gb_device_product(device)` 发送。`--no-mdns` 关闭 mDNS 通告，5353 绑定失败时只输出 warning。状态回调与每轮快照比较共同触发 `sample_mdns_refresh()`，按 `gb_mdns_advertisement_from_server()` 结果调用 `advertise` 或 `stop`，切换时打印 `[mDNS]` 日志。

`samples/common/gb_sample.c` 把 `gb_qr_encode()` 生成的附录 E.1 payload 做 URL 编码后打印为网页链接（`QR link`），默认指向 `https://gb-t-46456.github.io/gb-core/qrcode.html?data=...`，可用 `--qr-url URL` 覆盖页面地址；交互式终端（非 `TERM=dumb`）输出 OSC 8 可点击链接。`site/qrcode.html` 与 `site/qrcode.js` 是纯静态页面，从 `?data=` 或 `#data=` 读取 payload，在浏览器本地生成 SVG 二维码：内置 QR Code Model 2 编码器采用字节模式、ECC M、版本 1~8、最多 152 字节、4 模块静区并自动选择掩码，不依赖第三方库或外部接口；缺少参数或数据过长时显示错误。`site/index.html` 是站点首页，提供 C 版本协议栈的实现介绍、架构说明、快速开始、集成与移植指南以及文档链接；`.github/workflows/pages.yml` 在 push 到 `main` 或手动触发时将 `site/` 部署到 GitHub Pages。这些网页仅用于项目介绍与示例配网辅助，不进入 `gbcore`/`gbdevice` 或嵌入式固件构建。

## 测试

- `tests/test_codec.c`：字节序、变长长度、TLV/TLV8/嵌套 TLV、属性值严格编解码、CBOR、QR 编解码与回环、`GbProduct` 构造与运行时模型辅助函数。
- `tests/test_crypto.c`：SHA-256 / HMAC / HKDF / PBKDF2 已知向量、RFC 3610 AES-CCM、P-256 点与 ECDH、SPAKE2+、凭据解析与 Attestation 签名。
- `tests/test_transport.c`：传输帧编解码、可靠传输同步/分片/ACK/重传/重组、会话加密帧加解密与重放。
- `tests/test_stack.c`：用内存回环队列替代 UDP socket，驱动真实 `gb_server` 完成端到端流程与异常分支；通过 `GbProduct` 构造模型描述并故意放大配合较小的 `max_rx_buf` 以验证本地模型分段，同时保证足以容纳 Attestation 响应。`test_ble_netconfig` 以 BLE 模式回环（ATT_MTU 23 → MSS 16）覆盖关联/Provision、4 字节 MIC 会话、NetConfigReq/Resp 全部 TLV 与 VendorData 分片重组、NetConfigResult 0x51、回调错误、畸形 TLV、权限/承载/IP 拒绝、断连清理与 StatusReport 开关。
- `tests/test_ble.c`：表 8-1-7 广播载荷构造/解析往返与非法输入拒绝、非 IP 会话 4 字节 MIC 加解密/篡改拒绝、`gb_peer` BLE/IP 比较与格式化。
- `tests/test_mdns.c`：验证 `_ISp` / `_ISo` TXT 字段与顺序、ExtendData 为空与超长截断、状态推导与 `gb_server_set_acl` / 窗口开关 / 恢复出厂切换、PTR/SRV/TXT/A/ANY 与元查询应答、QU 位与大小写、压缩指针与去重、截断/畸形/容量不足输入、无 IPv4 时省略 A 记录、通告与 goodbye 的 TTL；仅链接 `gbcore`，不依赖 UDP socket。
- `tests/test_device.c`：通过 `gb_device_create()` 将生成照明产品代码、`gbdevice` 与真实 `gb_server` 组合，验证初始属性同步、getter/setter 钩子、动作处理器与 `gb_device_notify_property()` 经生成产品回写 GB 模型的链路，以及 gb_device 同时拥有并销毁 server。

测试可在 AddressSanitizer / UndefinedBehaviorSanitizer 下运行（`-DGB_ENABLE_SANITIZERS=ON`）。若工作区存在 `gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json`，CMake 会定义 `GB_TEST_CREDENTIALS_JSON`，栈测试自动启用证书链与签名验证分支。
