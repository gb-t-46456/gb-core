# gb-core 设计说明

`gb-core` 是 GB/T 46456 第 1 部分（局域网接入要求）设备端协议栈的 C99 实现。它把协议编解码、密码学、物模型、传输、安全会话与设备端服务编排放在一个不依赖操作系统（OS 仅通过平台适配层访问）的静态/共享库中，供桌面示例、嵌入式固件与测试工程复用。

## 分层结构

```
应用 / 示例设备（samples/）
  └─ gb_server_*            设备端业务与协议编排
       ├─ gb_session_*      安全会话帧封装（明文 / 加密）
       ├─ gb_reliable_*     可靠传输状态机（每对端一份）
       ├─ gb_platform_*     随机数 / 时间 / 睡眠（可替换）
       └─ gb_model / gb_qr / gb_crypto / gb_codec
可选：
  gbudp                       POSIX / Winsock2 UDP socket 适配器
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
| 平台适配 | `src/platform/gb_platform.c` | macOS / Linux / Windows / ESP-IDF / 用户自定义钩子 |
| UDP 适配 | `src/platform/gb_udp.c` | 可选 socket 收发与本地 IPv4 探测 |

## 物模型

物模型用纯 C 静态结构体描述（`gb_model_def` → `gb_service_def` → `gb_property_def` / `gb_action_def` / `gb_event_def`）：

- 属性支持 bool、uint8/16/32、int8/16/32、scaled16/32、string、bitmask8/16、uint8[]，并可附带 value-list、value-range（min/max/可选 step）、单位、缩放系数、最大长度。
- 运行时实例 `gb_model_instance` 保存每个属性的当前 `gb_value`；`gb_model_instance_init` 生成默认值，`gb_model_set_property_value` 做严格校验。
- `gb_model_decode_wire_strict` 校验线上长度、字符串 UTF-8 与最大长度、数值/位图/枚举约束，返回业务反馈码（2 格式错误、10 越界）。
- 本地模型响应由 `gb_model_encode_cbor` 生成：数字字符串 key 编为 CBOR 无符号整数，排序时数字 key（升序）在文本 key（`strcmp`）之前。
- 设备类型 URN 形如 `urn:gb-t-46456:device:<slug>:<codeHex>:...`，用于推导 category / modelID，`gb_server_config_init_from_model()` 可自动填充配置。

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
- Nonce（13 字节）：`Direction(1) || SessionFlag(1) || 对端 SessionID(2 LE) || MsgID(4 LE) || 0x00[5]`；AAD 为存在的 SrcDID / DstDID 拼接。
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

`samples/common/gb_sample.c` 提供统一运行器：解析命令行、加载凭据 JSON、打开 UDP 端口、创建 `gb_server`、打印设备信息与二维码，并循环执行 `gb_udp_receive` → `gb_server_handle_datagram` → `gb_server_tick` → 设备 `tick` 回调。`samples/common/gb_sample_models.c` 保存四个模板物模型；各示例目录只实现设备状态模拟与动作处理。

## 测试

- `tests/test_codec.c`：字节序、变长长度、TLV/TLV8/嵌套 TLV、属性值严格编解码、CBOR、QR 编解码与回环、物模型辅助函数。
- `tests/test_crypto.c`：SHA-256 / HMAC / HKDF / PBKDF2 已知向量、RFC 3610 AES-CCM、P-256 点与 ECDH、SPAKE2+、凭据解析与 Attestation 签名。
- `tests/test_transport.c`：传输帧编解码、可靠传输同步/分片/ACK/重传/重组、会话加密帧加解密与重放。
- `tests/test_stack.c`：用内存回环队列替代 UDP socket，驱动真实 `gb_server` 完成端到端流程与异常分支；模型描述故意放大配合较小的 `max_rx_buf` 以验证本地模型分段，同时保证足以容纳 Attestation 响应。

测试可在 AddressSanitizer / UndefinedBehaviorSanitizer 下运行（`-DGB_ENABLE_SANITIZERS=ON`）。若工作区存在 `gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json`，CMake 会定义 `GB_TEST_CREDENTIALS_JSON`，栈测试自动启用证书链与签名验证分支。
