# 移植指南（RTOS / MCU / ESP32）

`iish-core` 的核心库（`gbcore`）只依赖 C99 标准库与本仓库内置的 `src/base/`、`src/model/`、`src/stack/` 源码；OS 相关能力只通过 `gb_platform` 适配层访问。桌面平台已内置实现；移植到 ESP32、其他 MCU 或 RTOS 时，主要需要提供随机数、单调时钟与网络收发适配。设备集成统一使用 `gbdevice`（把 `gb-device-generator` 生成的 `GbProduct` 产品代码与 GB 协议栈绑定），它不依赖 `gbudp` 或操作系统 API，也不需要任何外部子模块。

## 1. 平台适配层

公开接口见 `include/gbcore/stack/platform/gb_platform.h`：

```c
void gb_platform_random(uint8_t *buffer, size_t length);
uint64_t gb_platform_monotonic_ms(void);
uint64_t gb_platform_wall_seconds(void);
void gb_platform_sleep_ms(uint32_t milliseconds);
```

`src/stack/platform/gb_platform.c` 按下列条件选择实现：

1. **`GB_PLATFORM_USER`**（优先级最高）：应用实现 `gb_port_random_bytes()` 与 `gb_port_monotonic_ms()`；`gb_platform_wall_seconds()` 默认使用 C 标准库 `time(NULL)`（需要 RTC 时可在应用中自行覆盖或保证 `time()` 可用），`gb_platform_sleep_ms()` 通过忙等单调时钟实现（MCU 上通常不需要调用，或可自行替换）。
2. **`ESP_PLATFORM` / `ESP32`**：使用 ESP-IDF 的 `esp_random()`、`esp_timer_get_time()`、`time()` 与 FreeRTOS `vTaskDelay()`，无需额外配置。
3. **`_WIN32`**：使用 `BCryptGenRandom`、`QueryPerformanceCounter`、`GetSystemTimeAsFileTime`、`Sleep`。
4. **POSIX（macOS / Linux / 其他类 Unix）**：使用 `getrandom` / `/dev/urandom`、`clock_gettime(CLOCK_MONOTONIC)`、`gettimeofday`、`nanosleep`。

注意：

- `gb_platform_random()` 在 POSIX 实现末尾有一个伪随机兜底，仅用于没有熵源的桌面测试环境；**生产 MCU 必须提供硬件/系统 CSPRNG**，否则安全会话与 PAKE 没有安全性。
- 单调时钟必须不倒退、正常产品生命周期内不回绕；建议毫秒精度。
- `gb_platform_sleep_ms()` 只被少量同步/辅助场景使用，主循环应以非阻塞方式运行。

### 自定义平台示例（裸机 / FreeRTOS）

编译时定义 `GB_PLATFORM_USER`，并在应用中提供钩子：

```c
#include "gbcore/stack/platform/gb_platform.h"

void gb_port_random_bytes(uint8_t *buffer, size_t length)
{
    /* 从硬件 TRNG / 系统熵源填充 buffer。 */
}

uint64_t gb_port_monotonic_ms(void)
{
    /* 返回毫秒级单调时间，例如 RTOS tick 换算或硬件定时器计数。 */
}
```

CMake 中为目标添加：

```cmake
target_compile_definitions(my_device PRIVATE GB_PLATFORM_USER)
```

### ESP-IDF

ESP-IDF 会自动定义 `ESP_PLATFORM`，平台实现直接可用。可以将 iish-core 作为 ESP-IDF component（例如放到 `components/iish-core`），在组件 `CMakeLists.txt` 中：

- 头文件路径加入 `include`（公共头文件位于 `include/gbcore/` 下的 base / model / stack 命名空间，内部子目录与 `src/` 一一对应）；
- `gbcore` 源码加入 `src/base/`、`src/model/` 与 `src/stack/`（不含 `src/stack/device/gb_device.c`、`src/stack/platform/gb_udp.c` 与 `src/stack/platform/gb_mdns_service.c`）；
- 设备集成再加入 `src/stack/device/gb_device.c` 与对应 `samples/<name>/gen/device/c/` 生成源码（含 `product/definition/`、`product/handler/`、`impl/` 与 `ProductCreate.c`）；
- 或者先用 CMake 交叉编译为静态库再链接进固件。

目标平台默认 `GB_BUILD_UDP=ON`，但 ESP-IDF/lwIP 环境通常关闭：

```cmake
set(GB_BUILD_UDP OFF CACHE BOOL "" FORCE)
set(GB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GB_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(GB_INSTALL OFF CACHE BOOL "" FORCE)
```

`GB_BUILD_UDP=OFF` 时仍会构建 `gbcore`、`gbdevice` 与测试套件（含 `test_device`），不会构建示例可执行文件；新增核心/设备集成功能不得依赖 `gbudp`。设备集成始终使用生成设备代码 + `gbdevice`。

`gbudp` 依赖 POSIX socket / Winsock；lwIP 或其他网络栈不要构建它。

## 2. 接入网络栈

协议栈不要求 UDP socket 模块。应用只需要：

1. 收到任意 UDP 数据报时，构造 `gb_peer`（IPv4 地址放在 `address[0..3]`，IPv6 地址放在 `address[0..15]` 并置 `is_ipv6 = true`，端口为网络字节序转换后的主机序），调用：

```c
gb_server_handle_datagram(server, &from, data, len);
```

2. 提供 `gb_server_send_fn` 回调，把 `data[0..len)` 发送到目标 `gb_peer`：

```c
static void send_to_peer(void *user, const gb_peer *to,
                         const uint8_t *data, size_t len)
{
    /* socket_sendto / raw lwIP pbuf / 串口网关；
     * to->bearer == GB_PEER_BEARER_BLE 时按 to->handle 发一条 GATT 通知。 */
}
```

### BLE 配网承载（第 1 部分 7.1.5 / 8.1.2.1 / 8.10）

协议栈不依赖蓝牙协议栈。若设备通过 BLE 配网（GATT 服务 `0xFFF0`，特征 `0xFFF1` 通知/可读、`0xFFF2` 写：

1. 广播载荷用纯 C99 的 `gb_ble_adv_build()`（`include/gbcore/stack/ble/gb_ble.h`）生成表 8-1-7 的 27–31 字节数据（Flags + Service Data 0xFFF0；Capability bit10=1 时附带 4 字符 ProductInfoQueryID，否则可带 ≤4 字节 ExtendData），平台 BLE 栈将其设为广播/扫描响应数据。
2. 每收到一次 GATT `0xFFF2` 写入（一条完整传输帧），调用 `gb_server_handle_ble_frame(server, conn_handle, att_mtu, data, len)`；`att_mtu` 传协商后的 ATT_MTU（0 或 <23 按 23 处理），BLE 对端 MSS = `max(att_mtu, 23) - 7` 随帧自动更新（对端上下文首次创建时生效，MTU 变化后下一帧更新）。
3. 发送回调中 `to->bearer == GB_PEER_BEARER_BLE` 的帧按 `to->handle` 以 GATT 通知发出（每条回调对应一次通知，即一条编码后的传输帧）。
4. 会话建立后服务端自动对该 BLE 会话使用 4 字节 MIC（§8.8.3.3）。
5. 安装 `gb_server_set_netconfig_callback()`；回调返回 `GB_NETCONFIG_SUCCESS` 后异步执行 Wi-Fi 连接，并通过 `gb_server_set_netconfig_callback` 的请求结构获取 SSID/口令/Country/BSSID/Channel。若 `config.netconfig_status_report = true`，NetConfigResp 的 `StatusReport=1`，连接结束后调用 `gb_server_report_netconfig_result(server, status_code)` 上报 `0x51`；否则 `StatusReport=0`，由发起端断开 BLE 后通过 mDNS 发现设备。
6. 平台 BLE 协议栈通常有自己的任务：把收到的写入/连接事件放入队列，在应用主任务中调用 `gb_server_handle_ble_frame()` 等接口以满足并发约束（见下）。GATT 断开时调用 `gb_server_ble_disconnected(server, conn_handle)` 释放会话、半开会话/关联与对端上下文。

3. 周期性（建议每 10 ms 或每次主循环）调用定时器：

```c
gb_server_tick(server, gb_platform_monotonic_ms());
```

设备入口统一通过 `gb_device_create()` 创建设备（协议栈 + 生成 `GbProduct` 产品代码），再用 `gb_device_server()` 取得 server 指针。先用临时产品实例读取模型元数据初始化配置：

```c
#include "gbcore/stack/device/gb_device.h"
#include "product/ProductCreate.h"

GbProduct *probe = GbProduct_Create("0000000000000000000000");
if (!probe) { /* 处理失败 */ }
gb_server_config config;
gb_server_config_init_from_product(&config, probe, "My Device");
GbProduct_Delete(probe);

gb_device *device = gb_device_create(
    &config, GbProduct_Create, ctx, send_to_peer);
gb_server *server = gb_device_server(device);
```

典型任务结构（FreeRTOS）：

```c
for (;;) {
    /* 阻塞等待网络报文或一个 10 ms 超时 */
    receive_packet_or_timeout(pkt, sizeof(pkt), 10);
    if (got_packet)
        gb_server_handle_datagram(server, &from, pkt, pkt_len);
    gb_server_tick(server, gb_platform_monotonic_ms());
    device_poll(device); /* 可选：更新设备状态并调用 gb_device_notify_property / 生成事件函数 */
}
```

也可以把收包放在独立网络任务中，但需要保证 `gb_server_handle_datagram`、`gb_server_tick` 与 `gb_device_notify_property` 等调用不会被并发执行（用互斥锁或消息队列串行化到同一任务）。设备业务只实现 `impl/product_impl.h` 中的读属性、写属性与动作函数，不需要调用 `gb_server_create()`、属性钩子或动作处理器注册接口。

### mDNS 通告（可选）

第 1 部分 8.1.1.5 的 mDNS 通告分两层，MCU 可按平台能力选择：

- **纯报文层（`gbcore`，始终可用）**：`include/gbcore/stack/mdns/gb_mdns.h` 不依赖 socket，`GB_BUILD_UDP=OFF` 时也会编译。
  - `gb_mdns_advertisement_from_server(server, bound_port, ipv4, &adv)` 按 server 状态生成通告描述（ACL 非空 → `_ISo._udp`；否则窗口打开 → `_ISp._udp`；否则返回 false，无需通告）；`adv.txt` 已是按 RFC 6763 编码的 TXT RDATA。
  - 应用收到发往组播组 `224.0.0.251:5353` 的 DNS 查询时调用 `gb_mdns_encode_response(&adv, query, len, out, sizeof(out))`，返回长度 > 0 时组播回复。
  - 状态变化时用 `gb_mdns_encode_announcement()` 发送非请求通告，撤回时用 `gb_mdns_encode_goodbye()`（TTL=0）；建议启动立即通告、1 秒后再发一次、之后每 60 秒重发（TTL 为 120 秒），并自行维护发送定时器。
- **socket 应答器（`gbudp`，仅 POSIX / Winsock2）**：`include/gbcore/stack/platform/gb_mdns_service.h` 封装了 UDP 5353 绑定（`SO_REUSEADDR`，系统支持时加 `SO_REUSEPORT` 与系统 mDNS 共存）、224.0.0.251 组播加入、非阻塞查询应答与周期通告。lwIP / ESP-IDF 等环境不要编译 `gb_mdns_service.c`；如 lwIP 开启 `LWIP_MDNS_RESPONDER`，也可以复用 `gb_mdns_advertisement_from_server()`/`gb_mdns_encode_*()` 生成 TXT 与报文内容，由 lwIP 或自建 UDP 组播收发。
- 设备应用需要维护 mDNS 状态刷新：`gb_server` 不提供 ACL/窗口变化回调，可在主循环比较 `gb_server_snapshot_get()` 的 `window_open`/`acl_count`（或依赖 `--no-window` 等自身状态机）后重新生成通告并调用 `advertise` / `stop`。

### OTA（IF-12，可选）

`src/stack/server/gb_server_ota.c` 实现第 1 部分 §8.12 IF-12 协议层（OpCode `0x62`–`0x6E`、TLV8 编解码、会话路由与 ACL、回调/上报/状态 API），纯 C99，不依赖 `gbudp` 或平台存储。应用只需提供平台能力并调用公开 API（定义见 `include/gbcore/stack/server/gb_server.h`，协议细节见 `doc/DESIGN.md`）：

1. **安装回调**：调用 `gb_server_set_ota_callbacks(server, &ops, user)`；`gb_server_ota_ops` 字段均可选（未安装对应回调时，`0x64`/`0x66` 返回 `37 ERR_NOT_SUPPORTED`，`0x6D` 回退到内置状态）：
   - `get_current_version(user, out, cap)`：返回运行固件版本字符串（1–64 字节，如 `"0.2.0"`）；
   - `upgrade_request(user, job_id, request, decision)`：收到 `0x66` 时评估是否接受升级，填写 `decision->upgrade_ready`（`GB_OTA_READY_NO`/`NOW`/`DELAY`，可带 `delay_seconds` 与 `reason`）并返回 `GB_OTA_SUCCESS` 或 `GB_OTA_ERR_*`。**不要在该回调中阻塞下载**：只做参数/空间/时间/在线检查并把任务投递到平台工作任务，返回后由工作任务异步执行；
   - `query_status(user, status)`：`0x6D` 查询时返回当前/历史任务状态（`has_task`、`job_id`、`new_version`、`progress`、`upgrade_status`、`errno`）；无任务/无历史时返回 false（`0x6E` RetCode 19）；
   - `available_result(user, ret_code)`：`0x62` 的 `0x63` 响应到达时回调，用于重试/记录。
2. **主动上报**：在应用主任务（与其它 `gb_server_*` 调用同一任务串行执行）中调用：
   - `gb_server_ota_report_available(server, has_update, new_version, release_note)` 发送 `0x62`（不排队，无活动 READ 会话返回 false；`has_update=true` 时 `new_version` 必填 ≤64 字节，`release_note` 可选 ≤255 字节）；
   - `gb_server_ota_report_progress(server, progress)`（0–100）与 `gb_server_ota_report_result(server, success, errno_code, new_version)` 发送 `0x6C`；无 READ 会话时 iish-core 记录 pending（最终结果优先），在下次会话建立时自动补发。最终结果只应上报一次，平台可在发送后尽快调用 `gb_server_ota_set_status()` 同步状态并清除 iish-core 待发标志，避免重复补发；
   - `gb_server_ota_set_status(server, &status)` 设置/恢复任务状态（例如重启后从持久化存储读回最终结果）；`gb_server_ota_get_status()` 读取当前状态。
3. **权限**：IF-12 请求只在已建立的安全会话内处理；`0x64`/`0x6D` 需 READ 权限，`0x66`/`0x68`/`0x6A` 需 CONTROL 权限，不足返回 `15 ERR_UNAUTHORIZED`；`0x68`–`0x6B` 是路径 B/C，路径 A 设备对控制会话返回 `37 ERR_NOT_SUPPORTED`。`0x62` / `0x6C` 发送给所有处于活动 READ 权限会话的控制单元。
4. **持久化与恢复**：平台应把任务（`job_id`、目标版本、进度）与最终结果（成功/失败、`errno_code`、版本）存入 NVS 等非易失存储；重启后调用 `gb_server_ota_set_status()` 恢复，控制单元可随时用 `0x6D/0x6E` 查询，最终结果在 READ 会话建立后补发。
5. **平台不需要实现的部分**：TLV8 编解码、`0x66` 字段校验（`Size`/`Hash` 32 字节/`HashAlg` 仅 SM3=1 或 SHA256=2/`CurrentVersion`/`NewVersion` ≤64/`Url` 必须 `https://` 且 ≤255/`ReleaseNote`/`Extend` ≤255）、`JobID` 生成与 `0x67` 响应编码、状态机字段与延迟补报均由 iish-core 负责。HTTPS 下载、SHA-256 校验、写 Flash、设置启动分区与 rollback 由平台实现（ESP32 可参考 `iish-lightbulb-esp32` 的 `main/ota.c`）。

## 3. 内存与资源

- 本实现使用标准 C 堆分配（`src/base/portable/gb_alloc.c` 的 `gb_calloc` / `gb_free` 封装 `malloc` / `calloc` / `realloc` / `free`，凭据 JSON 解析使用 `src/base/json/` 的内置 JSON 模块）。移植时需提供足够堆空间，或按需裁剪功能。
- 每个服务端的对端上下文上限为 `GB_SERVER_MAX_PEERS`（默认 8），会话上限 `GB_SERVER_MAX_SESSIONS`（8），ACL 记录上限默认 32（可配置），动作处理器上限 16（`GB_SERVER_MAX_ACTION_HANDLERS`）。
- 可靠传输默认单消息最大 65535 字节、接收缓冲 8192 字节、重组缓冲按消息动态分配；MCU 上可调小 `gb_reliable_config.max_rx_buf`（注意本地模型与 Attestation 证书链响应需要足够大的接收缓冲区，例如带完整证书链的 Attestation 响应约 942 字节）。
- 生成的 `GbProduct` 产品树在设备创建时由 `GbProduct_Create()` 动态分配（每个服务/属性/动作/值列表/范围各占堆内存），`gb_server` 还会派生紧凑的运行时模型描述符与属性值存储；`gb_device_destroy()` 会一并释放。资源紧张的设备应通过精简 `model.json`、调整接收缓冲与并发上限来控制内存。
- `gb-device-generator`、`tools/generate_samples.py`（以及入口脚本 `gen.sh` / `gen.bat`）只在开发主机上运行，生成的 `gen/device/c/**` C 源码随仓库保存；MCU 构建只需编译 `src/base/`、`src/model/`、`src/stack/`（不含 `gb_udp.c`、`gb_mdns_service.c`）、`src/stack/device/gb_device.c` 与对应 `samples/<name>/gen/device/c/**`，不要把 Node.js、`gb-device-generator` 或 Python 带入固件运行时。设备集成统一使用生成代码 + `gb_device`。
- 示例运行器、UDP 适配器与测试不参与嵌入式固件构建，可以通过 CMake 选项关闭（`GB_BUILD_SAMPLES=OFF`、`GB_BUILD_TESTS=OFF`、`GB_BUILD_UDP=OFF`、`GB_INSTALL=OFF`）。`samples/common/` 中的共享运行器（含二维码网页链接输出）只用于开发主机上的示例程序；`site/` 下的项目介绍页与二维码页面仅由 GitHub Pages 静态托管，核心库与 `gbdevice` 均不依赖它们。

## 4. 凭据与 Attestation

- 无凭据时可以不链接证书相关功能：`gb_server_config.credentials` 默认 `NULL`，设备仍可完成关联、会话与业务交互，Attestation 返回 `GB_ASSOC_CERT_NOT_FOUND`。
- 有凭据时，主机侧可用 `gb_credentials_from_json_text()` 加载 JSON 或 `gb_credentials_from_pem_memory()` 从 PEM 构造；嵌入式设备建议在主机上解析/准备凭据后，将设备私钥标量、PEM 与长度前缀证书链以常量或安全存储方式写入设备，并自行填充 `gb_credentials` 所需字段（字段定义见 `include/gbcore/stack/crypto/gb_crypto.h`）。
- 存储在设备上的私钥应放在受保护存储区（如 ESP32 NVS 加密分区 / eFuse / 外部安全芯片），不要把私钥硬编码在公开固件中。
- 凭据 JSON 解析使用仓库内置的 `src/base/` JSON 模块；如果设备端只使用静态凭据结构，可以不调用 JSON 加载入口，但当前库仍会编译 `gb_credentials.c`，并包含内置 `src/base/` 模块。

## 5. 编译与集成检查清单

- [ ] 选择平台实现：POSIX / Windows / ESP-IDF 自动生效，其他环境定义 `GB_PLATFORM_USER` 并实现两个钩子。
- [ ] 提供可靠的 CSPRNG（不要依赖桌面兜底伪随机）。
- [ ] 提供毫秒级单调时钟，并在主循环/定时任务中定期调用 `gb_server_tick()`。
- [ ] 把收到的 UDP 报文交给 `gb_server_handle_datagram()`，并在发送回调中正确投递到 `gb_peer`（IPv4/IPv6 与端口字节序）。
- [ ] 若使用 BLE 配网：核对 `gb_ble_adv_build()` 生成的广播（0xFFF0 Service Data、27/31 字节）、GATT 0xFFF2 写入 → `gb_server_handle_ble_frame()`、0xFFF1 通知 → 发送回调、断连 → `gb_server_ble_disconnected()`，以及 NetConfig 回调与 `StatusReport` 行为；确认非 IP 会话加密帧 MIC 为 4 字节。
- [ ] 若设备需要无屏局域网发现：在目标网络栈上接入 mDNS（MCU 复用 `gb_mdns_encode_*()` + 自建 UDP 组播收发；桌面可用 `gbudp` 的 `gb_mdns_service`），并验证 `_ISp._udp` / `_ISo._udp` 的发布、切换与 goodbye。
- [ ] 若设备支持 OTA：注册 `gb_server_set_ota_callbacks()`（至少 `get_current_version` 与 `upgrade_request`，异步投递下载任务并尽快返回）；确认 READ/CONTROL 权限映射，`0x62` 未收到 `0x63` 时按需重试，最终 `0x6C` 只上报一次并在 READ 会话建立后补发；平台持久化任务与结果并在重启后 `gb_server_ota_set_status()` 恢复；核对路径 B/C `0x68`–`0x6B` 返回 `37`、路径 A 设备下载走 HTTPS + 哈希校验 + 平台回滚机制。
- [ ] 串行化协议栈 API 调用，避免多任务并发访问同一 `gb_server`。
- [ ] 关闭不需要的 CMake 目标（UDP / 示例 / 测试 / 安装）；确认固件工程包含 `src/base/`、`src/model/`、`src/stack/` 与生成的 `gen/device/c/**`。
- [ ] 预留足够堆空间，并按产品需要调整对端数、会话数、ACL 上限与可靠传输接收缓冲。
- [ ] 设备入口只调用 `gb_device_create()` 并用 `gb_device_server()` 取得 server，退出时调用 `gb_device_destroy()`。
- [ ] 在目标平台运行冒烟测试：同步握手、产品信息明文读取、PBKDF/PAKE 关联、会话建立、属性读写、上报与恢复出厂；同时验证 `gb_device_sync_properties()`、远端写/动作与本地 `gb_device_notify_property()` 上报。
- [ ] 与控制端/移动端联调时确认加密会话帧互通。会话 Nonce 按表 8-8-7 为 12 字节（`Direction(1) || SessionFlag(1) || SessionID(2 LE) || MsgID(4 LE) || 0x00[4]`）；MIC 为 IP 8 字节 / 非 IP（BLE 等）4 字节；`test_transport` 内置由 `iish-core-swift` 生成的已知答案帧向量用于回归。
