# AGENTS.md

面向后续 AI / 开发者的项目速览。开始工作前请先读本文件、`doc/DESIGN.md` 与 `doc/PORTING.md`。

## 项目是什么

本仓库是 GB 智能家居互联互通（GB/T 46456 第 1 部分：局域网接入要求）**设备端协议栈**的跨平台 C99 实现：

- 目标平台：macOS / Windows / Linux、RTOS 与 MCU（ESP32 等）；协议核心只依赖 C99 标准库与可替换的 `gb_platform` 适配层。
- 可选模块 `gbudp` 提供 POSIX / Winsock2 UDP socket 适配与 mDNS 应答器（UDP 5353，`_ISp._udp` / `_ISo._udp`）；其他网络栈直接调用 `gb_server_handle_datagram()`。BLE 配网（7.1.5 GATT STP + 8.1.2.1 广播 + 8.10 NetConfig）核心支持由 `gb_ble`、`gb_server_handle_ble_frame()` / `gb_server_ble_disconnected()` 与 NetConfig 回调提供，不依赖任何蓝牙协议栈；平台 BLE 适配（如 NimBLE）留在固件应用中。
- 提供四个示例设备（调光照明、智能插座、温湿度传感器、电动窗帘），物模型以 `samples/<name>/model.json` 描述，由 `gen.sh` / `gen.bat`（包装 `tools/generate_samples.py`）调用 `gb-device-generator` 生成完整 `GbProduct` 产品代码（`gen/device/c/`），示例只实现生成契约中的读属性、写属性、动作与设备行为。
- 设备集成只有“生成设备代码 + `gbdevice`”这一条路径：`gb_device_create()` 创建并绑定协议栈与生成产品代码，开发者只需实现 `impl/product_impl.h` 的读写动作函数。
- 仓库源码自包含：公开头文件统一在 `include/gbcore/`（base / model / stack，内部子目录与 `src/` 一一对应），实现源码在 `src/base/`、`src/model/`、`src/stack/`；不依赖外部子模块或第三方运行时，命名统一以 `gb_` / `Gb` 开头。

## 硬性约束

1. **C99，可移植**。公共头文件与核心实现只使用 C99 标准库；平台相关代码集中在 `src/stack/platform/`。不使用 POSIX 专有 API 作为核心依赖，不引入第三方运行时；全部使用本仓库 `src/base/`、`src/model/`、`src/stack/` 源码。设备应用统一经 `gbdevice` + 生成代码接入，不提供手写 C 物模型直连的应用模式。
2. **平台钩子可替换**。裸机 / RTOS 通过编译宏 `GB_PLATFORM_USER` 提供 `gb_port_random_bytes()` 与 `gb_port_monotonic_ms()`；ESP-IDF 目标已内置 `ESP_PLATFORM` / `ESP32` 分支；desktop 使用 POSIX / Windows 实现。
3. **可选 UDP 模块**。`GB_BUILD_UDP=OFF` 时必须仍能构建核心库、`gbdevice` 与测试（含 `test_device`，测试不依赖 UDP socket）；新增核心/设备集成功能不得依赖 `gbudp`。
4. **协议实现对齐共享规范**。参考同工作区 `gb-core-swift` 的协议行为（`Sources/GBStack`、`Sources/GBTransport`、`Sources/GBModel`、`Sources/GBCodec`、`Sources/GBCrypto`、`Sources/GBPairing`）。修改行为需保持两端一致，必要时同步更新 C 测试与文档。
5. **规格以第 1 部分 Markdown 为准**：`/Users/ouyang/works/gb-iish/gb-docs/gb-iot/智能家居互联互通_第1部分_局域网接入要求_12221500_清稿.md`。第 1 部分与第 2 部分操作码 / mDNS 键不一致时以第 1 部分为准。**不要读取 `gb-iot/doc/` 里的 docx（用户明确要求）；只有用户明确核对原件时才动它**。
6. **物模型 URN 命名空间固定为 `gb-iish`**，不要写回 `gb-spec`。
6.1 **物模型代码生成**：`samples/*/gen/` 全部由 `./gen.sh`（Windows 用 `gen.bat`）生成并随仓库提交，**不要手写修改生成文件**。脚本包装 `python3 tools/generate_samples.py [--only NAME]`，调用 `gb-device-generator --role device --lang c` 直接以原始 `model.json` 生成 `samples/<name>/gen/device/c/`（生成完整 `GbProduct` 树与处理器，携带类型 URN、格式、访问位、缩放、范围/步长、值列表、单位、动作/事件参数等全部元数据；生成器原生支持 `scaled16/32`、`bitmask8/16`、`uint8_array`、`timed-write`、`argument`/`scene` 与事件参数，不需要清理或映射模型），不再生成独立的 `gb_model.c/.h` 模型表。修改物模型请改 `model.json` 后重新生成；设备行为写在 `product_impl.c`（实现 `impl/product_impl.h` 声明）与 `main.c` 的少量装配代码中。设备入口只调用 `gb_device_create()`（创建并拥有 server，`gb_device_server()` 取 server，`gb_device_destroy()` 一并释放），应用不直接使用 `gb_server_create()`、属性钩子或动作注册（仅供 gbdevice 内部与协议测试）。重新生成需要 Node.js >= 18、`gb-device-generator`（`npm install -g gb-device-generator`，可用 `--generator PATH` 或 `$GB_DEVICE_GENERATOR` 指定，工作区中同级的 `../gb-device-generator/dist/cli.js` 也会自动使用）与 Python 3。设备集成 API 见 `include/gbcore/stack/device/gb_device.h`（`gb_device_create()`、属性 getter/setter、动作自动注册、事件与属性变化通知转发）。
7. **改动实现必须同步文档**：涉及行为或接口时更新 `README.md`、`doc/DESIGN.md`、`doc/PORTING.md` 与本文件。
8. **`.DS_Store` 与 `build/` 不提交**；shell 命令使用绝对路径或先 `cd` 到本仓库，避免 cwd 漂移写错文件。
9. **不得破坏工作区其他仓库的未提交改动**（`gb-docs`、`gb-iot-html`、`gb-iot/doc`、`gb-iot/media` 等）。不要提交或推送，除非用户明确要求。

## 模块速查

```
include/gbcore/base/    基础库公开头文件（gb_base.h 总头文件；ret / buffer / container / json / log / portable / string）
include/gbcore/model/   物模型对象框架公开头文件（gb_model.h 总头文件；device / operation / product / xid）
include/gbcore/stack/   公开协议 C API（codec / crypto / device / mdns / platform / qr / server / transport）
src/base/               内置基础库（ret / buffer / container / json / log / portable / string）
src/model/              物模型对象框架实现（device / operation / product / xid）
src/stack/codec/        gb_codec.c：字节序、变长长度、TLV/TLV8、属性值线上编解码、CBOR
src/stack/ble/          gb_ble.c：8.1.2.1 表 8-1-7 BLE 广播载荷构造/解析（Flags + Service Data 0xFFF0，27–31 字节）
src/stack/crypto/       SHA-256/HMAC/HKDF/PBKDF2、AES-128-CCM、P-256、SPAKE2+、凭据
src/stack/qr/           gb_qr.c：附录 E.1 配网二维码、CRC16/IH、`gb://` 精简格式兼容
src/stack/mdns/         gb_mdns.c：8.1.1.5 mDNS 通告描述（_ISp/_ISo TXT）与 DNS 应答/通告/goodbye 报文编解码（纯 C99，无 socket）
src/stack/transport/    gb_transport.c 可靠传输；gb_session.c 安全会话帧
src/stack/server/       gb_server.c 核心与传输整合（含 UDP/BLE 入口与断连清理）；gb_server_association.c 关联；
                        gb_server_session.c 会话/ACL/心跳；gb_server_business.c 产品信息/模型/业务；
                        gb_server_netconfig.c NetConfigReq/Resp/Result（0x4F/0x50/0x51）；
                        gb_server_ota.c IF-12 OTA（0x62–0x6E、TLV8、回调/上报/状态）
src/stack/support/      gb_runtime.c：GbProduct → 运行时描述符、校验、严格解码、CBOR 模型编码
src/stack/device/       gb_device.c：生成设备入口（gb_server + GbProduct 生成产品代码，目标 gbdevice）
src/stack/platform/     gb_platform.c 平台适配；gb_udp.c 可选 UDP socket 适配器；
                        gb_mdns_service.c 可选 mDNS 组播应答器（UDP 5353，随 gbudp 构建）
samples/                四个示例设备（model.json + gen/device/c/ 生成代码 + product_impl.c + main.c）与共享运行器（打印二维码网页链接、发布 mDNS 通告）
site/                   GitHub Pages 静态站点：index.html 项目介绍与开发者指南；qrcode.html + qrcode.js 客户端生成二维码
.github/workflows/      pages.yml：push 到 main / 手动触发时部署 site/ 到 GitHub Pages
tools/generate_samples.py  物模型 JSON → gb-device-generator 生成 GbProduct 设备代码
gen.sh / gen.bat        重新生成示例代码的入口脚本（macOS/Linux 与 Windows）
tests/                  test_codec / test_crypto / test_transport / test_stack / test_mdns / test_ble / test_device
```

## 协议实现要点（避免踩坑）

- **分层**：传输帧 → 安全会话层（明文/加密）→ 业务层 `OpCode(1) | Data`。多字节整数除注明外均为小端。
- **可靠传输同步**：SyncRequest 无选项；SyncResponse 带响应方 4 字节随机数 `syncNonce` 与参数；SyncConfirm 必须回显 SyncResponse 的随机数。默认 MSS 1400、窗口 4、接收缓冲 8192、最大消息 65535。服务端每个对端的可靠传输由 `gb_peer_context` 按默认配置创建。
- **安全会话 Nonce**：`Direction(1) || SessionFlag(1) || SessionID(对端,2 LE) || MsgID(4 LE) || 0x00[4]`，共 12 字节（与第 1 部分表 8-8-7 及 `gb-core-swift` 一致；曾误用 13 字节导致 C 设备丢弃 Swift/App 加密帧）。AAD = `[SrcDID] || [DstDID]`。先校验 MIC 再检查 `msgId > rx_msg_id`。MIC 默认 8 字节（IP），`gb_session_cipher_set_mic_length()` 可设为 4 字节（BLE/SLE/SLB 非 IP 承载，第 1 部分 §8.8.3.3）；`gb_server_handle_session_finish()` 按 `gb_peer.bearer != GB_PEER_BEARER_IP` 自动设置。
- **BLE 承载与 NetConfig（7.1.5 / 8.1.2.1 / 8.10）**：`gb_peer` 新增 `bearer`（`GB_PEER_BEARER_IP=0` / `GB_PEER_BEARER_BLE=1`）与 `handle`（BLE 连接句柄），`gb_peer_set_ble()` 构造 BLE 对端；`gb_server_handle_ble_frame(server, conn_handle, att_mtu, data, len)` 接收一个 GATT 0xFFF2 写入的完整传输帧，对端上下文 MSS 动态取 `max(att_mtu, 23) - 7`（表 7-1-13）；`gb_server_ble_disconnected()` 清理该连接的会话、半开会话/关联、缓存响应与对端上下文。GATT 服务 UUID `0xFFF0`、通知/可读特征 `0xFFF1`、写特征 `0xFFF2`（7.1.5），发送回调对 BLE 对端每次调用即一条通知载荷。NetConfig（BLE/SLE 为 `0x4F` NetConfigReq / `0x50` NetConfigResp / `0x51` NetConfigResult）：仅接受非 IP 承载且会话权限为 ALL；TLV8 tag `0x01` SSID（1–32）、`0x02` Password（8–64）必选，`0x03` Country（2 大写字母）、`0x04` BSSID（6）、`0x05` Channel（u16 LE）、`0x0F` VendorData 可选；通过 `gb_server_set_netconfig_callback()` 交给应用执行接入，回调返回 `GB_NETCONFIG_*` 码（0 成功，11 不支持/参数无效，12–18 扫描/关联/DHCP 失败）；`config.netconfig_status_report=true` 时成功响应 `StatusReport=1`，应用随后用 `gb_server_report_netconfig_result(server, status_code)` 上报 `0x51`；否则 `StatusReport=0` 由发起端断开并经 mDNS 发现。格式错误/非 BLE 承载/权限不足统一回 RetCode 11（标准表无独立参数错误码）。
- **业务 TLV**：业务 tag 2 字节 `CID<<8 | PID/AID/EID`（CID 高字节在前），嵌套 tag 1 字节 PID；变长长度 1 字节 <0x80，2 字节 `110xxxxx 10xxxxxx`，3 字节 `1110xxxx 10xxxxxx 10xxxxxx`。**成功项** `[tag2][varLen][value]`；**失败项** `[tag2][0x00][feedback u16 LE]`（共 5 字节，不是普通 TLV，通用 TLV 解码器无法直接混合解析）。
- **操作码**：属性读 `0x58/0x59`、写 `0x5A/0x5B`、定时写 `0x5C`、动作 `0x5D/0x5E`、定时动作 `0x5F`、属性上报 `0x60`、事件上报 `0x61`、心跳 `0x4A`、ACL 查询 `0x21/0x22`、删除 `0x23/0x24`、通知 `0x25`；不支持的操作码回 `0xFF | opcode`。
- **返回码**：`0 SUCCESS`、`1 FAILURE`、`11 PARTIAL_SUCCESS`、`12 VALID_TIME_EXPIRED`、`13 TIMED_VALIDATION_UNSUPPORTED`、`14 TIME_NOT_SYNCHRONIZED`。定时写/调用校验顺序：14 → 12 → 13。
- **本地模型**：请求 `JobID u32 LE | Offset u32 LE`；首段响应带 `RetCode | 存储形式 | SHA256 | Segment`；分段 `JobID4 | TotalSize4 | Offset4 | SegLen2 | Data`。响应分段大小受对端 `max_rx_buf` 约束。
- **CBOR**：数字字符串 key 按无符号整数编码（`"2"` → `0x02`），排序时数字 key 在前、其余字符串按 `strcmp`；测试断言已按此语义校验。
- **配网二维码**：附录 E.1 能力位 2 与 5 同时置位；口令来源 `0x03 scanProductQR`；No-OOB 禁止携带；`m` 厂商扩展 `v1.` 承载 DID 后 8 字节、地址、端口。实现约定见 `gb_qr.c` 与 `gb-core-swift/doc/PAIRING_QR.md`。
- **mDNS 通告（8.1.1.5）**：状态规则与 Swift `refreshAdvertisement()` 一致：ACL 非空 → `_ISo._udp.local`（已关联）；否则配置关联窗口打开 → `_ISp._udp.local`（未关联）；否则不通告。实例名 = DID 22 位小写十六进制，主机名 = DID 后 6 字节 12 位小写十六进制 + `.local`。TXT 键按第 1 部分表 8-1-5 / 8-1-6：`_ISp` 含 `Version`、`DeviceID`、`BrandID`、`CategoryID`、`DescriptionCode`、`Capability`（`config.capability`）、`ProductInfoQueryID` 与可选 `ExtendData`（≤64 字符）；`_ISo` 含 `Version`、`Capability`（`config.associated_capability`）、`ProductInfoQueryID`、`ModelID`（hex 小写）、`HeartbeatPeriod`。TTL 120 秒（≥120），SRV/TXT/A 带 cache-flush 位；应答 PTR 查询带 PTR（answer）+ SRV/TXT/A（additional），`_services._dns-sd._udp.local` 元查询返回服务类型 PTR；通告为 PTR/SRV/TXT/A 四条，goodbye 时 TTL=0；本机 IPv4 全 0 时不发 A 记录。核心 `gb_mdns.c` 无 socket，`gbudp` 中的 `gb_mdns_service.c` 负责 5353 组播（`SO_REUSEADDR`+`SO_REUSEPORT`，启动立即通告、1 秒后重发、每 60 秒周期重发，切换/停止/关闭发 goodbye）。
- **配置关联**：PBKDFParamReq 35 字节；上下文 `SHA256("<GB IISH PAKE V1>" || 请求载荷 || 完整响应载荷)`。静态口令使用配置 salt/iterations；动态口令每次新 salt、iter=1；No-OOB 固定参数。AttestReq 使用 `i2rKey`、nonce `0x41||0x00[11]`、明文 `Nonce16 | CertChainFlag1`、MIC8；无凭据返回 `GB_ASSOC_CERT_NOT_FOUND(0x0F)` 且不计失败次数。Provision 使用 `HKDF(kae[16..31], salt=kae[0..31], info="provision")` 派生 LTK / SK。
- **业务返回与 ACL**：读只读/只写属性按反馈码返回；无控制权限的写请求返回失败并附 `UNAUTHORIZED` 失败项；ACL 查询/删除需要全部权限。
- **IF-12 OTA（`gb_server_ota.c`）**：操作码 `0x62`/`0x63` 可升级版本上报/响应、`0x64`/`0x65` 读版本、`0x66`/`0x67` 升级指令/响应、`0x68`/`0x69` 通知开始、`0x6A`/`0x6B` 分包传输、`0x6C` 进度/结果上报（单向无应答）、`0x6D`/`0x6E` 查询/响应；独立于物模型返回码的 `GB_OTA_*` 码（0 成功，11–38 错误，如 15 UNAUTHORIZED、16 SERVICE_UNAVAILABLE、24 NO_UPDATE、25 IN_PROGRESS、29 INSUFFICIENT_STORAGE、30 HASH_MISMATCH、31 DOWNLOAD_FAIL、32 FLASH_WRITE_FAIL、33 VERIFY_FAIL、34 VERSION_INCOMPATIBLE、35 ABORTED、37 NOT_SUPPORTED、38 BUSY）。TLV8 tag 按报文区分：`0x62` 为 `0x01` NewVersion、`0x02` ReleaseNote；`0x66` 为 `0x01` Size(u32 LE)、`0x02` Hash(32B)、`0x03` HashAlg、`0x04` CurrentVersion、`0x05` NewVersion、`0x06` Url（必须 `https://`、8–255 字节）、`0x07` ReleaseNote、`0x08` Extend；`0x67` 为 `0x01` UpgradeReady、`0x02` JobID(u32 LE)、`0x03` Delay_seconds(u32 LE)、`0x04` Reason；`0x65` 为 `0x01` CurrentVersion；`0x6C`/`0x6E` 为 `0x01` UpgradeStatus、`0x02` JobID(u32 LE)、`0x03` Errno(u16 LE)、`0x04` NewVersion；重复 tag/畸形 TLV8/超长返回 11（缺失必填参数），未知 HashAlg 返回 37（仅 SM3=1、SHA256=2）。权限：`0x64`/`0x6D` 及 `0x62`/`0x6C` 只读，`0x66`/`0x68`/`0x6A` 控制；不足 `15`。`0x66` 由 `gb_server_set_ota_callbacks()` 的 `upgrade_request` 回调决定 `UpgradeReady`（0/1/2，>2 归 0），接受时 gb-core 生成非 0 随机 `JobID` 并在 `0x67` 返回（`0x67` 不带 DID；`0x69` 带 DID 11B + 1B，`0x6B` 带 DID 11B + u32 0 + u32 0）；`0x68`–`0x6B` 路径 B/C 在路径 A 设备对控制会话返回 `37`（非控制会话 `15`）。`0x62` 不排队（无会话返回 false），`0x63` 仅匹配最近一次 `0x62` 的 TxID 并回调 `available_result`；`0x6C` 无 READ 会话时暂存 pending（最终结果优先）并在新 READ 会话建立时经 `gb_server_ota_on_session_established()` 补发；`0x6E` 无任务状态返回 `19 JOB_NOT_FOUND`。`gb_server_ota_report_available/progress/result`、`gb_server_ota_set_status/get_status` 为公开 API，`query_status` 回调可覆盖内置状态。平台需自行实现 HTTPS 下载、哈希校验、写 Flash 与回滚（见 `doc/PORTING.md`）。
- **平台**：`gb_platform_random` 失败兜底仅用于桌面测试，MCU 必须实现硬件/系统 RNG。

## 构建、测试与示例

```bash
cmake -S . -B build -DGB_BUILD_TESTS=ON -DGB_WARNINGS_AS_ERRORS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Sanitizer：

```bash
cmake -S . -B build-sanitize -DGB_BUILD_TESTS=ON -DGB_ENABLE_SANITIZERS=ON
cmake --build build-sanitize -j
ctest --test-dir build-sanitize --output-on-failure
```

测试套件：

- `test_codec`：字节序、变长长度、TLV/TLV8、属性值严格编解码、CBOR、QR、物模型辅助函数。
- `test_crypto`：SHA-256/HMAC/HKDF/PBKDF2、RFC 3610 AES-CCM、P-256、SPAKE2+、凭据解析与签名。
- `test_transport`：传输帧编解码、可靠传输同步/分片/重传/重组、会话帧加解密与重放。
- `test_stack`：UDP 数据报回环下的完整设备流程与异常分支（产品信息、本地模型分段、关联/Attestation/Provision、ACL/窗口、会话、属性/动作/事件、心跳、恢复出厂），以及 BLE 模式回环（ATT_MTU 23 / MSS 16 分片、4 字节 MIC 会话、NetConfigReq/Resp 全 TLV、NetConfigResult 0x51、回调错误码、畸形 TLV、权限/承载/IP 拒绝、断连清理、StatusReport 开关）与 IF-12 OTA（0x62/0x63 上报与 TxID 匹配、0x64/0x65 读版本、0x66/0x67 字段校验与 JobID/UpgradeReady 0/1/2/Delay/Reason、0x6D/0x6E 状态查询与 19 JOB_NOT_FOUND、ACL 只读/控制权限、路径 B/C 0x68–0x6B 返回 37、无会话时 0x6C 延迟补报）；若检测到 `../gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json` 会自动启用凭据相关断言（编译宏 `GB_TEST_CREDENTIALS_JSON`）。
- `test_ble`：表 8-1-7 广播载荷构造/解析（27 字节无可选、31 字节 PID、31 字节 ExtendData、字符集/长度/畸形 AD 拒绝）、会话 4 字节 MIC 加解密与与 8 字节 MIC 不互通、`gb_peer` BLE/IP 比较与格式化。
- `test_mdns`：mDNS 通告描述（`_ISp` / `_ISo` TXT 字段、状态切换、ExtendData 截断）与 DNS 报文编解码（PTR/SRV/TXT/A/ANY 查询应答、元查询、大小写与 QU 位、压缩指针、畸形与截断输入、输出容量、通告与 goodbye TTL）；仅链接 `gbcore`，不依赖 socket。
- `test_device`：通过 `gb_device_create()` 编译并连接生成照明产品的 `GbProduct` 代码，验证初始属性同步、getter/setter 钩子、动作处理器、`gb_device_notify_property()` 回写 GB 模型以及 gb_device 释放其拥有的 server。

示例冒烟运行：

```bash
./build/samples/gb_sample_lighting --verbose
```

示例启动时默认打印附录 E.1 二维码网页链接（`--qr-url URL` 可覆盖基础地址），交互式终端输出 OSC 8 可点击链接；网页 `site/qrcode.html?data=...`（也支持 `#data=...`）在浏览器本地生成二维码，不加载第三方资源。站点首页 `site/index.html` 提供 C 协议栈实现介绍、架构、构建测试、集成、物模型生成与移植文档，二者均由 `pages.yml` 部署。

示例运行器在 `gbudp` 可用时默认打开 mDNS 应答器（UDP 5353；`--no-mdns` 关闭），启动 banner 打印 `advertise` 行（`_ISp._udp` / `_ISo._udp` / `(none)` / `disabled`），状态变化（窗口开关、ACL 增删、恢复出厂）时自动切换通告并输出 `[mDNS]` 日志；macOS 可用 `dns-sd -B _ISp._udp local` 验证。

开发时注意 warnings-as-errors 与 `-Wconversion` / `-Wsign-conversion` 等严格告警；新增核心源文件需加入顶层 `CMakeLists.txt` 的 `GB_CORE_SOURCES`（`gb_device.c` 属于独立的 `gbdevice` 目标）。
