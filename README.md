# gb-core

GB 智能家居互联互通（GB/T 46456 第 1 部分：局域网接入要求）**设备端**协议栈的跨平台 C99 实现。

面向 mac / Windows / Linux、RTOS 与各类 MCU（ESP32 等）设计：核心协议逻辑只依赖 C99 标准库与一个很小的平台适配层；UDP socket 适配器为可选模块，裸机或 lwIP/FreeRTOS+TCP/Zephyr 等环境可以直接把收到的报文交给 `gb_server_handle_datagram()`。

## 特性

- **编解码**：字节序、变长长度、业务 TLV / 嵌套 TLV / TLV8、属性值线上格式、CBOR（本地模型）。
- **密码学**：SHA-256、HMAC、HKDF、PBKDF2、AES-128-CCM、P-256（ECDH / ECDSA）、SPAKE2+、设备凭据与证书链。
- **配网二维码**：附录 E.1 表 E.1 载荷、CRC16/IH、E.1.7 口令、base64url、`m` 厂商扩展，兼容旧版 `gb://` 与 `gb-t-46456://add`。
- **物模型**：C 结构体描述设备/服务/属性/动作/事件，运行时实例与约束校验，CBOR 编码用于本地模型查询。
- **传输层**：传输帧编解码、可靠传输（同步握手、分片、ACK、重传、重组、不可靠帧透传）。
- **安全会话**：明文/加密帧、MsgHeader 混淆、AES-CCM 加解密、MsgID 重放检查。
- **设备端协议栈**：配置关联（PBKDF → PAKE → Attest → Provision）、ACL 查询/删除、会话建立/关闭、产品信息、本地模型分段查询、属性读写/定时写、动作调用/定时调用、属性上报、事件上报、心跳、配置关联窗口与恢复出厂。
- **示例设备**：调光照明、智能插座、温湿度传感器、电动窗帘，均带 UDP 命令行运行器与完整物模型。

## 目录结构

```
include/gbcore/        公开头文件（C API）
src/codec/             字节序、变长长度、TLV/TLV8、值编解码、CBOR
src/crypto/            SHA-256/HMAC/HKDF/PBKDF2、AES-CCM、P-256、SPAKE2+、凭据
src/model/             物模型定义与实例、约束校验、CBOR 编码
src/qr/                附录 E.1 配网二维码编解码
src/transport/         传输帧与可靠传输、安全会话帧
src/stack/             设备端服务编排（关联、会话、ACL、产品信息、业务）
src/platform/          跨平台平台适配与可选 UDP socket 模块
samples/               四个示例设备与共享运行器
tests/                 CTest 测试套件（codec / crypto / transport / stack）
doc/DESIGN.md          架构与协议实现说明
doc/PORTING.md         RTOS / MCU（ESP32 等）移植指南
third_party/tiny-core  必需子模块（凭据 JSON 解析与小内存分配）
third_party/tiny-spec  参考规范子模块（当前不参与库编译）
```

## 依赖

- C99 编译器与 CMake ≥ 3.16。
- Git 子模块 `third_party/tiny-core`（构建必需；凭据 JSON 解析使用其 JSON 与分配器接口）。若通过安装包或独立目录提供，可设置 `CMAKE_PREFIX_PATH` 查找 `tinycore`，或设置 `-DGB_TINYCORE_DIR=/path/to/tiny-core`。
- `third_party/tiny-spec` 作为规范参考保留，可随子模块一并初始化，不参与编译。
- `gbudp` 可选模块在 POSIX 使用 socket，在 Windows 使用 Winsock2；不需要网络栈适配器的 MCU 可以关闭它。

初始化子模块：

```bash
git submodule update --init --recursive
```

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
| `GB_BUILD_UDP` | `ON` | 构建 POSIX/Winsock UDP 适配器 `gbudp` |
| `GB_ENABLE_SANITIZERS` | `OFF` | 库、测试与示例启用 ASan/UBSan |
| `GB_WARNINGS_AS_ERRORS` | `OFF` | 警告视为错误 |
| `GB_INSTALL` | 顶层工程时为 `ON` | 生成安装与 `find_package(gbcore)` 规则 |
| `GB_TINYCORE_DIR` | 空（使用子模块） | 指定 tiny-core 源码目录 |

安装后可通过 `find_package(gbcore)` 使用 `gbcore::gbcore` 与可选的 `gbcore::udp`。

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
--no-window         启动时关闭配置关联窗口
--window SECONDS    配置关联窗口时长（默认 600 秒）
--no-timed          关闭定时命令校验
--no-auto-report    关闭属性变化自动上报
--verbose           输出调试日志与周期状态
--help              显示帮助
```

四个示例分别对应标准设备模板：

- `gb_sample_lighting`：`dimming-lighting`，支持开关、亮度、渐变时间、默认上电状态、动作 `toggle` / `dev-identify`。
- `gb_sample_smart_socket`：`smart-socket`，支持开关动作、指示灯、功率统计与告警、童锁，周期模拟功率变化。
- `gb_sample_temperature_sensor`：`temperature-humidity-sensor`，周期模拟温湿度与电量变化并自动上报。
- `gb_sample_curtain`：`electric-curtain`，支持开/关/暂停/点动、位置百分比、运行时间与限位模拟。

无凭据模式下协议栈仍可完成普通关联与会话，但不会响应证书链签名（Attestation）；传入 `--credentials` 后启用。

## 集成方式

最小设备端集成：

```c
#include "gbcore/gb_server.h"
#include "gbcore/gb_platform.h"

static void send_datagram(void *user, const gb_peer *to,
                          const uint8_t *data, size_t len)
{
    /* 通过 UDP / lwIP / 串口网关发送到 to。 */
}

gb_server_config config;
gb_server_config_init_from_model(&config, &my_model, "My Device");

gb_server *server = gb_server_create(&config, &my_model, my_ctx, send_datagram);
gb_server_set_action_handler(server, 2, 1, my_action_handler, my_ctx);

/* 收到任何 UDP 报文时： */
gb_server_handle_datagram(server, &from_peer, data, len);

/* 周期性推进定时器（建议 10 ms 左右）： */
gb_server_tick(server, gb_platform_monotonic_ms());

/* 本地属性变化 / 事件： */
gb_server_set_property(server, 2, 1, &value, true);
gb_server_emit_event(server, 2, 1, NULL);
```

应用只需提供 `gb_server_send_fn` 与平台钩子，协议栈会自行维护每个对端的可靠传输、会话加密、关联窗口、ACL 与业务状态。完整示例见 `samples/`。

## 文档

- [doc/DESIGN.md](doc/DESIGN.md)：模块划分、协议分层、状态机与实现要点。
- [doc/PORTING.md](doc/PORTING.md)：平台适配、ESP32 / RTOS / MCU 集成、资源与裁减建议。
- [AGENTS.md](AGENTS.md)：仓库约束与开发约定。

## 规范参考

实现依据 GB/T 46456 第 1 部分（局域网接入要求）与第 4 部分物模型相关约定，设备模型描述与凭据格式以本仓库代码及 `third_party/tiny-spec` 参考为准。
