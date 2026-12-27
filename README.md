# gb-core

GB 智能家居互联互通（GB/T 46456 第 1 部分：局域网接入要求）**设备端**协议栈的跨平台 C99 实现。

面向 mac / Windows / Linux、RTOS 与各类 MCU（ESP32 等）设计：核心协议逻辑只依赖 C99 标准库与一个很小的平台适配层；UDP socket 适配器为可选模块，裸机或 lwIP/FreeRTOS+TCP/Zephyr 等环境可以直接把收到的报文交给 `gb_server_handle_datagram()`，BLE GATT 承载则交给 `gb_server_handle_ble_frame()`。

## 特性

- **编解码**：字节序、变长长度、业务 TLV / 嵌套 TLV / TLV8、属性值线上格式、CBOR（本地模型）。
- **密码学**：SHA-256、HMAC、HKDF、PBKDF2、AES-128-CCM、P-256（ECDH / ECDSA）、SPAKE2+、设备凭据与证书链。
- **配网二维码**：附录 E.1 表 E.1 载荷、CRC16/IH、E.1.7 口令、base64url、`m` 厂商扩展，兼容旧版 `gb://` 与 `gb-t-46456://add`。
- **mDNS 通告（8.1.1.5）**：`gbcore` 内置纯 C99 的 DNS-SD 报文编解码（`_ISp._udp` 未关联 / `_ISo._udp` 已关联，TXT 字段与设备状态规则与 `gb-core-swift` 一致）；可选 `gbudp` 应答器在 UDP 5353 应答 PTR/SRV/TXT/A 查询，启动通告、周期重发与 goodbye 撤销。
- **物模型与代码生成**：设备功能由 `samples/*/model.json` 描述，`tools/generate_samples.py` 调用 `gb-device-generator` 生成完整的 `GbProduct` 产品模型代码（`samples/<name>/gen/device/c/`）；`GbProduct` 树同时保存全部协议元数据，运行时校验与 CBOR 本地模型查询直接由它派生。
- **单一设备集成路径**：`gbdevice`（公开头文件 `gbcore/stack/device/gb_device.h`）通过 `gb_device_create()` 创建协议栈并绑定生成的产品代码；开发者只需在 `product_impl.c` 中实现 `impl/product_impl.h` 声明的读属性、写属性与执行方法。
- **传输层**：传输帧编解码、可靠传输（同步握手、分片、ACK、重传、重组、不可靠帧透传）。
- **安全会话**：明文/加密帧、MsgHeader 混淆、AES-CCM 加解密（12 字节会话 Nonce，与标准及 `gb-core-swift` 一致；IP 承载 MIC 8 字节，BLE/SLE/SLB 非 IP 承载 MIC 4 字节）、MsgID 重放检查。
- **设备端协议栈**：配置关联（PBKDF → PAKE → Attest → Provision）、ACL 查询/删除、会话建立/关闭、产品信息、本地模型分段查询、属性读写/定时写、动作调用/定时调用、属性上报、事件上报、心跳、配置关联窗口与恢复出厂。
- **BLE 配网（7.1.5 / 8.1.2.1 / 8.10）**：BLE 广播载荷构造/解析（表 8-1-7：Flags + Service Data 0xFFF0，27–31 字节，含 ProductInfoQueryID 或 ExtendData）；GATT STP 帧入口 `gb_server_handle_ble_frame()`（MSS = ATT_MTU − 7）与断连清理 `gb_server_ble_disconnected()`；NetConfigReq/Resp/Result（`0x4F/0x50/0x51`，TLV8 凭据、回调与 `gb_server_report_netconfig_result()`）。
- **IF-12 OTA（8.12，路径 A）**：`gb_server_ota.c` 提供控制端/设备 OTA 协议：`0x62/0x63` 可用更新上报与确认（TxID 匹配后回调应用）、`0x64/0x65` 当前版本查询、`0x66/0x67` 升级命令（TLV8 参数）与升级决策、`0x6C` 进度/最终结果上报、`0x6D/0x6E` 任务状态查询；路径 B/C 的 `0x68–0x6B` 返回 `NOT_SUPPORTED(37)`。应用通过 `gb_server_set_ota_callbacks()` 注册当前版本、升级决策、状态查询与 0x63 结果回调，并用 `gb_server_ota_report_available()/report_progress()/report_result()` 主动上报；无读权限会话时进度与最终结果缓存到读会话建立后补发（`0x62` 不缓存），任务状态持久化由应用负责（`gb_server_ota_set_status()/get_status()`）。
- **示例设备**：调光照明、智能插座、温湿度传感器、电动窗帘，均由 JSON 物模型生成代码，示例只实现属性读写、动作与状态模拟。

## 目录结构

```
include/               公开头文件（gbcore 命名空间，子目录与 src 一一对应）
  gbcore/base/           基础库（gb_base.h 总头文件；ret / buffer / container / json / log / portable / string）
  gbcore/model/          物模型对象框架（gb_model.h 总头文件；device / operation / product / xid）
  gbcore/stack/          协议栈与设备集成公开头文件（ble / codec / crypto / device / mdns / platform / qr / server / transport）
src/                   源码实现
  base/                  基础库实现（ret / buffer / container / json / log / portable / string）
  model/                 物模型对象框架实现（device / operation / product / xid）
  stack/                 协议栈实现
    ble/                 BLE 广播载荷（表 8-1-7）构造与解析（纯 C99，无蓝牙协议栈依赖）
    codec/               字节序、变长长度、TLV/TLV8、值编解码、CBOR
    crypto/              SHA-256/HMAC/HKDF/PBKDF2、AES-CCM、P-256、SPAKE2+、凭据
    qr/                  附录 E.1 配网二维码编解码
    mdns/                8.1.1.5 mDNS 通告描述与 DNS 应答/通告/goodbye 报文编解码（纯 C99，无 socket）
    transport/           传输帧与可靠传输、安全会话帧
    server/              设备端服务编排（关联、会话、ACL、产品信息、业务、NetConfig 配网、IF-12 OTA（gb_server_ota.c））
    device/              gb_device.c：生成设备入口（gb_server + 生成 GbProduct）
    support/             内部运行时模型视图（GbProduct → 紧凑描述符、校验、CBOR）
    platform/            跨平台平台适配、可选 UDP socket 模块与 mDNS 组播应答器（gbudp）
samples/               四个示例设备：model.json、生成代码 gen/device/c/、手写 product_impl.c / main.c
tools/generate_samples.py  物模型 JSON → gb-device-generator 生成 GbProduct 设备代码
gen.sh / gen.bat       重新生成示例代码的入口脚本（macOS/Linux 与 Windows）
site/                  GitHub Pages 静态站点：index.html（协议栈介绍与使用指南）与 qrcode.html / qrcode.js（浏览器本地生成二维码）
.github/workflows/     pages.yml：push 到 main 时部署 site/ 到 GitHub Pages
tests/                 CTest 测试套件（codec / crypto / transport / stack（含 IF-12 OTA）/ mdns / ble / device）
doc/DESIGN.md          架构与协议实现说明
doc/PORTING.md         RTOS / MCU（ESP32 等）移植指南
```

`src/base/`、`src/model/` 与 `src/stack/` 是本仓库内置源码，不依赖外部子模块或第三方运行时；公共头文件统一位于 `include/gbcore/`，按 `base` / `model` / `stack` 与 `src/` 相同的小模块子目录组织（`gb_base.h`、`gb_model.h` 为各层总头文件）。`src/stack/support/` 中的运行时描述符与 `GbProduct` 一一对应，仅供协议实现内部使用。

## 依赖

- C99 编译器与 CMake ≥ 3.16。
- 重新生成示例代码需要 Node.js >= 18、`gb-device-generator`（`npm install -g gb-device-generator`，也可用 `--generator`、`$GB_DEVICE_GENERATOR` 或 PATH 指定；工作区中同级的 `../gb-device-generator/dist/cli.js` 也会自动使用）以及 Python 3；日常构建使用仓库中已提交的生成代码，无需安装这些工具。
- `gbudp` 可选模块在 POSIX 使用 socket，在 Windows 使用 Winsock2；不需要网络栈适配器的 MCU 可以关闭它。

## 构建与测试

```bash
cmake -S . -B build -DGB_BUILD_TESTS=ON -DGB_WARNINGS_AS_ERRORS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Sanitizer 构建（AddressSanitizer + UndefinedBehaviorSanitizer）：

```bash
cmake -S . -B build-sanitize -DGB_BUILD_TESTS=ON -DGB_ENABLE_SANITIZERS=ON
cmake --build build-sanitize -j
ctest --test-dir build-sanitize --output-on-failure
```

主要 CMake 选项：

| 选项 | 默认值 | 说明 |
| --- | --- | --- |
| `BUILD_SHARED_LIBS` | `OFF` | 构建共享库 |
| `GB_BUILD_TESTS` | 顶层工程时为 `ON` | 构建 `tests/` |
| `GB_BUILD_SAMPLES` | 顶层工程时为 `ON` | 构建四个示例设备 |
| `GB_BUILD_UDP` | `ON` | 构建 POSIX/Winsock UDP 适配器 `gbudp`（含可选 mDNS 应答器 `gb_mdns_service`） |
| `GB_ENABLE_SANITIZERS` | `OFF` | 库、测试与示例启用 ASan/UBSan |
| `GB_WARNINGS_AS_ERRORS` | `OFF` | 警告视为错误 |
| `GB_INSTALL` | 顶层工程时为 `ON` | 生成安装与 `find_package(gbcore)` 规则 |

安装后可通过 `find_package(gbcore)` 使用 `gbcore::gbcore`、`gbcore::device` 与可选的 `gbcore::udp`。

## 物模型 JSON 与代码生成

示例设备的物模型以 JSON 描述（如 `samples/lighting/model.json`），生成流程如下：

1. 编辑 `samples/<name>/model.json`。
2. 运行生成脚本：
   - macOS / Linux：`./gen.sh`（可带 `--only <name>` 只生成指定示例）
   - Windows：`gen.bat`（参数相同）
   - 也可以直接运行 `python3 tools/generate_samples.py [--only <name>]`。
3. 脚本调用 `gb-device-generator --spec samples/<name>/model.json --role device --lang c --out samples/<name>/gen`，直接使用原始物模型生成 `samples/<name>/gen/device/c/`：
   - `product/ProductCreate.h/.c`：产品工厂 `GbProduct *GbProduct_Create(const char *serialNumber)`；
   - `product/definition/`：各服务、属性、动作的 `GbProduct` / `GbService` / `GbProperty` / `GbAction` 构造代码，携带类型 URN、描述、格式、访问位、单位、缩放系数、值范围/步长、值列表、动作输入/输出参数与事件参数等完整 GB 元数据；
   - `product/handler/` 与 `product/definition/`：`onGet` / `onSet` / `onInvoke` 处理器；
   - `impl/product_impl.h`：需要开发者实现的属性 getter/setter 与动作函数声明；必要时生成 `impl/event_occurred.h/.c`、`impl/action_results.h/.c` 与 `impl/combination_values.h/.c`。

   生成器原生支持 GB 格式与约束（`scaled16/32`、`bitmask8/16`、`uint8_array`、`timed-write`、`argument`/`scene` 与事件参数等），不需要再清理或映射模型，也不再生成独立的 `gb_model.c/.h` 表；`GbProduct` 树就是唯一的模型来源。
4. 实现 `gen/device/c/impl/product_impl.h` 中声明的属性 getter/setter 与动作函数（参考各示例的 `product_impl.c`）；这是开发者唯一需要编写的设备业务代码。局部状态变化用 `gb_device_notify_property()` 上报，事件使用生成的事件函数（如 `event_3_1_overheat_protection()`）。
5. `main.c` 把生成的产品工厂（`GbProduct_Create`）与网络收发回调传给 `gb_device_create()`，并提供 `setup` / `tick` 回调。协议栈会自动把 `GbProduct` 转换为运行时视图，用于本地模型响应、属性值校验与业务处理。

生成代码随仓库提交，构建和运行示例不需要 Node.js、`gb-device-generator` 或 Python；修改物模型后重新运行生成脚本并连同 `gen/` 一起提交。`gb_device` 通过生成的 `GbProduct` 属性读写、动作调用、事件通知和属性变化通知完成协议栈与设备行为的对接，不依赖 `gbudp`。

## 示例设备

示例程序默认监听临时 UDP 端口，打印 DID、静态口令、本地地址与附录 E.1 配网二维码，然后进入收发循环；按 `Ctrl+C` 退出。

```bash
./build/samples/gb_sample_lighting
./build/samples/gb_sample_smart_socket --port 46456
./build/samples/gb_sample_temperature_sensor --verbose
./build/samples/gb_sample_curtain --credentials /path/to/credentials.json
```

通用选项：

```
--port N            监听 UDP 端口（默认 0，自动分配）
--host ADDR         二维码中公布的局域网地址（默认自动探测）
--passcode CODE     11 位 E.1.7 静态口令
--did HEX           22 位十六进制 DID
--credentials FILE  设备凭据 JSON（可选，启用 Attestation 签名与证书链）
--qr-url URL        二维码网页地址（默认 https://gb-t-46456.github.io/gb-core/qrcode.html）
--no-window         启动时关闭配置关联窗口
--window SECONDS    配置关联窗口时长（默认 600 秒）
--no-mdns           关闭 mDNS 通告（默认开启，仅 gb_udp 可用时生效）
--no-timed          关闭定时命令校验
--no-auto-report    关闭属性变化自动上报
--verbose           输出调试日志与周期状态
--help              显示帮助
```

启动 banner 会打印物模型类型 URN、DID、地址、口令、`advertise`、`QR payload` 与 `QR link`。`advertise` 显示当前 mDNS 通告状态（`_ISp._udp (<DID>._ISp._udp.local)`、`_ISo._udp (...)`、`(none)`、`disabled (--no-mdns)` 或 `(unavailable)`）。`QR link` 指向 `qrcode.html` 并携带 URL 编码后的附录 E.1 payload；交互式终端会额外输出 OSC 8 可点击链接。点击链接后由浏览器本地生成可扫描的二维码，页面同时支持 `?data=` 与 `#data=` 两种参数形式。自动探测多网卡地址可能选错，需确保 `--host` 是控制端可访问的局域网地址（`127.0.0.1` 会在 banner 中提示）。

运行示例时会默认在 UDP 5353 发布 mDNS 通告：启动（配置关联窗口打开、无 ACL）发布 `_ISp._udp`；完成关联或 ACL 非空后切换为 `_ISo._udp`；窗口关闭且无 ACL 时发送 goodbye 并停止通告；恢复出厂后按新窗口状态重新发布。macOS 可用 `dns-sd -B _ISp._udp local` 或 `dns-sd -L <DID> _ISp._udp local` 查看；`--no-mdns` 可关闭通告，端口 5353 绑定失败时只打印 warning，不影响协议服务。

### 网页二维码

`site/index.html` 是项目首页，包含 C 版本协议栈的实现概览、分层架构、快速构建与测试命令、开发者集成示例、物模型代码生成流程、移植说明与文档索引；`site/qrcode.html` 与 `site/qrcode.js` 提供配网二维码页面。它们由 `.github/workflows/pages.yml` 在 push 到 `main` 或手动触发时部署到 GitHub Pages（需在仓库 Settings → Pages 中将 Source 设为 GitHub Actions）。访问：

```
https://gb-t-46456.github.io/gb-core/
https://gb-t-46456.github.io/gb-core/qrcode.html?data=<URL 编码后的 payload>
```

即可显示二维码；也接受 `#data=<payload>`（payload 只留在浏览器本地，不随请求发送到服务器）。页面在浏览器本地生成 SVG 二维码，不加载第三方资源；缺少参数或 payload 超过 152 字节时会显示提示。`--qr-url URL` 可覆盖页面地址，便于本地预览或私有部署。

四个示例分别对应标准设备模板：

- `gb_sample_lighting`：`dimming-lighting`，支持开关、亮度、渐变时间、默认上电状态、动作 `toggle` / `dev-identify`。
- `gb_sample_smart_socket`：`smart-socket`，支持开关动作、指示灯、功率统计与告警、童锁，周期模拟功率变化。
- `gb_sample_temperature_sensor`：`temperature-humidity-sensor`，周期模拟温湿度与电量变化并自动上报。
- `gb_sample_curtain`：`electric-curtain`，支持开/关/暂停/点动、位置百分比、运行时间与限位模拟，以及过热保护事件。

各示例目录结构一致：`model.json` 为物模型源文件，`gen/device/c/` 为生成代码，`product_impl.c` 实现生成的属性/动作契约与设备状态，`main.c` 仅装配产品工厂与回调。共享运行器先创建产品实例读取模型元数据以初始化 `gb_server_config`，再通过 `gb_device_create()` 一次性创建服务器与生成设备，调用 `setup`、同步初始属性，再把 `gb_device *` 传给 `tick` 回调；退出时调用 `gb_device_destroy()` 同时释放服务器。启动时还会打印附录 E.1 配网二维码网页链接，点击后在浏览器中显示二维码。

无凭据模式下协议栈仍可完成普通关联与会话，但不会响应证书链签名（Attestation）；传入 `--credentials` 后启用。

## mDNS 通告

第 1 部分 8.1.1.5 的局域网发现使用 mDNS/DNS-SD：

- 未关联且配置关联窗口打开：发布 `_ISp._udp.local`；已关联（ACL 非空）：发布 `_ISo._udp.local`；窗口关闭且无 ACL：不通告。该状态规则与 `gb-core-swift` 的 `GBDeviceServer.refreshAdvertisement()` 一致。
- 实例名为 22 位小写十六进制 DID（`<DID>._ISp._udp.local`），主机名为 DID 后 6 字节的 12 位小写十六进制加 `.local`。
- `_ISp` TXT：`Version`、`DeviceID`、`BrandID`、`CategoryID`、`DescriptionCode`、`Capability`、`ProductInfoQueryID`，`config.extend_data` 非空时追加 `ExtendData`（≤64 字符）；`_ISo` TXT：`Version`、`Capability`、`ProductInfoQueryID`、`ModelID`（小写 hex）、`HeartbeatPeriod`。记录 TTL 120 秒（≥120），SRV/TXT/A 带 cache-flush 位。
- 应答 PTR/SRV/TXT/A/ANY 查询与 `_services._dns-sd._udp.local` 服务枚举元查询；启动与状态变化时发送非请求通告（PTR/SRV/TXT/A），之后每 60 秒重发，切换或停止时发送 TTL=0 的 goodbye。

核心报文层位于 `gbcore`（`include/gbcore/stack/mdns/gb_mdns.h`，纯 C99、无 socket，`GB_BUILD_UDP=OFF` 时仍可用）：

```c
#include "gbcore/stack/mdns/gb_mdns.h"

gb_mdns_advertisement adv;
if (gb_mdns_advertisement_from_server(server, bound_port, ipv4, &adv)) {
    /* adv.kind 为 GB_MDNS_KIND_UNASSOCIATED / ASSOCIATED；kind == NONE 时无需通告。 */
    uint8_t packet[768];
    size_t len = gb_mdns_encode_response(&adv, query, query_len, packet, sizeof(packet));
    /* len > 0 时把 packet 发往 224.0.0.251:5353；非请求通告用 gb_mdns_encode_announcement，
       撤销用 gb_mdns_encode_goodbye。 */
}
```

可选 socket 应答器位于 `gbudp`（`include/gbcore/stack/platform/gb_mdns_service.h`），绑定 UDP 5353（`SO_REUSEADDR` + 可用时 `SO_REUSEPORT`）、加入 224.0.0.251 组播组并处理查询与定时通告：

```c
#include "gbcore/stack/platform/gb_mdns_service.h"

char error[64];
gb_mdns_service *mdns = gb_mdns_service_open(error, sizeof(error));
/* 状态变化后（如窗口开关、ACL 变更、恢复出厂）： */
if (kind != GB_MDNS_KIND_NONE)
    gb_mdns_service_advertise(mdns, &adv, now_ms);
else
    gb_mdns_service_stop(mdns, now_ms);
/* 主循环每次迭代： */
gb_mdns_service_poll(mdns, now_ms);
/* 退出时：gb_mdns_service_close(mdns)，会先发送 goodbye。 */
```

## 集成方式

gb-core 只保留一条设备集成路径：**model.json → 生成设备代码 → 实现读属性 / 写属性 / 执行方法**。设备应用不需要手写模型表，也不需要自行注册属性钩子或动作处理器。

1. 编写 `model.json`，运行 `./gen.sh`（Windows 用 `gen.bat`）生成 `gen/device/c/`。
2. 在 `product_impl.c` 中实现 `gen/device/c/impl/product_impl.h` 声明的 getter、setter 与 `invoke_*` 动作函数。
3. 在应用入口创建产品实例读取模型元数据以填充配置，再调用 `gb_device_create()` 一次性创建 GB server 并绑定生成产品代码，通过 `gb_device_server()` 驱动收包与定时器。

```c
#include "gbcore/stack/device/gb_device.h"
#include "product/ProductCreate.h" /* 生成：GbProduct_Create */
#include "impl/product_impl.h"    /* 生成：需要实现的读/写/动作契约 */

static void send_datagram(void *user, const gb_peer *to,
                          const uint8_t *data, size_t len)
{
    /* 通过 UDP / lwIP / 串口网关发送到 to。 */
}

/* 先读取生成产品的模型元数据（类型 URN 等）来初始化协议配置。 */
GbProduct *probe = GbProduct_Create("0000000000000000000000");
if (!probe) { /* 处理失败 */ }
gb_server_config config;
gb_server_config_init_from_product(&config, probe, "My Device");
GbProduct_Delete(probe);

/* 创建设备（协议栈 + 生成产品代码）；device 拥有 server。 */
gb_device *device = gb_device_create(
    &config, GbProduct_Create, my_ctx, send_datagram);
if (!device) { /* 处理失败 */ }
gb_server *server = gb_device_server(device);

/* 初始化应用状态后同步初始属性（不触发上报）。 */
gb_device_sync_properties(device);

/* 收到任意 UDP 报文时： */
gb_server_handle_datagram(server, &from_peer, data, len);

/* 收到 BLE GATT 0xFFF2 写入的完整传输帧时（att_mtu 为协商后的 ATT_MTU）： */
gb_server_handle_ble_frame(server, conn_handle, att_mtu, data, len);
/* GATT 断开时清理该连接的对端上下文与会话： */
gb_server_ble_disconnected(server, conn_handle);

/* 周期性推进定时器（建议 10 ms 左右）： */
gb_server_tick(server, gb_platform_monotonic_ms());

/* 本地状态变化时按属性上报： */
gb_device_notify_property(device, 2, 1);

/* 生成的事件函数： */
(void)event_3_1_overheat_protection(gb_device_product(device));

/* 退出时销毁 device（同时销毁其拥有的 server）： */
gb_device_destroy(device);
```

`gb_device_create()` 自动完成属性读写、动作与事件的绑定：远端读属性走生成的 `onGet`、写属性走生成的 `onSet`、动作调用走生成的 `invoke_*`；生成产品的 `properties-changed` / `event-occurred` 通知再转回 GB 属性更新与事件上报。`gb_server_create()`、`gb_server_set_property_hooks()`、`gb_server_set_action_handler()` 等底层接口仅供 gbdevice 内部与协议测试使用，不是应用集成接口。完整示例见 `samples/`。

### OTA（IF-12，可选）

OTA 不是物模型属性，应用通过 `gb_device_server()` 取得的 `gb_server` 注册 OTA 回调并主动上报（回调在协议栈调用上下文执行，必须快速返回，耗时工作交给应用自己的任务）：

```c
#include "gbcore/stack/server/gb_server.h"

static uint8_t on_ota_upgrade(void *user, uint32_t job_id,
                              const gb_ota_upgrade_request *req,
                              gb_ota_upgrade_decision *decision)
{
    /* 校验并排入升级任务队列；立即应答时设置 decision->upgrade_ready = GB_OTA_READY_NOW。 */
    decision->upgrade_ready = GB_OTA_READY_NOW;
    return GB_OTA_SUCCESS;
}

static bool on_ota_version(void *user, char *out, size_t out_cap)
{
    return snprintf(out, out_cap, "%s", FW_VERSION) < (int)out_cap;
}

gb_server_ota_ops ops = {
    .get_current_version = on_ota_version,
    .upgrade_request = on_ota_upgrade,
    /* .query_status / .available_result 可选 */
};
gb_server_set_ota_callbacks(server, &ops, user);

/* 发现新版本、升级进度与最终结果（成功 => 100 + NewVersion；失败 => UpgradeStatus=1 + Errno）： */
gb_server_ota_report_available(server, true, "2.1.0", "release note");
gb_server_ota_report_progress(server, 42);
gb_server_ota_report_result(server, true, 0, "2.1.0");

/* 重启后恢复持久化的任务/结果状态（不主动发送）： */
gb_server_ota_set_status(server, &persisted_status);
```

`0x66` 的 TLV8 参数（`Size`/`Hash`/`HashAlg`/`CurrentVersion`/`NewVersion`/`URL`/`ReleaseNote`/`Extend`）解析到 `gb_ota_upgrade_request`，`gb_server` 只做格式与权限校验，业务决策由 `upgrade_request` 回调返回 `GB_OTA_SUCCESS` 或 `GB_OTA_ERR_*`。固件下载、校验、切换与持久化均由应用实现。

## 文档

- [doc/DESIGN.md](doc/DESIGN.md)：模块划分、协议分层、状态机与实现要点。
- [doc/PORTING.md](doc/PORTING.md)：平台适配、ESP32 / RTOS / MCU 集成、资源与裁减建议。
- [AGENTS.md](AGENTS.md)：仓库约束、物模型生成流程与开发约定。

## 规范参考

实现依据 GB/T 46456 第 1 部分（局域网接入要求）与第 4 部分物模型相关约定，设备模型描述与凭据格式以本仓库代码与同工作区 `gb-core-swift` / 规范 Markdown 为准。
