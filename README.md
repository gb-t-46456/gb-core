# gb-core

GB 智能家居互联互通（GB/T 46456 第 1 部分：局域网接入要求）**设备端**协议栈的跨平台 C99 实现。

面向 mac / Windows / Linux、RTOS 与各类 MCU（ESP32 等）设计：核心协议逻辑只依赖 C99 标准库与一个很小的平台适配层；UDP socket 适配器为可选模块，裸机或 lwIP/FreeRTOS+TCP/Zephyr 等环境可以直接把收到的报文交给 `gb_server_handle_datagram()`。

## 特性

- **编解码**：字节序、变长长度、业务 TLV / 嵌套 TLV / TLV8、属性值线上格式、CBOR（本地模型）。
- **密码学**：SHA-256、HMAC、HKDF、PBKDF2、AES-128-CCM、P-256（ECDH / ECDSA）、SPAKE2+、设备凭据与证书链。
- **配网二维码**：附录 E.1 表 E.1 载荷、CRC16/IH、E.1.7 口令、base64url、`m` 厂商扩展，兼容旧版 `gb://` 与 `gb-t-46456://add`。
- **物模型与代码生成**：设备功能由 `samples/*/model.json` 描述，`tools/generate_samples.py` 调用 `gb-device-generator` 生成 TinySpec 设备代码（`samples/<name>/gen/device/c/`）以及设备集成层使用的 GB 物模型表（`gen/gb_model.c/.h`）；运行时实例与约束校验、CBOR 编码用于本地模型查询。
- **单一设备集成路径**：`gbdevice`（公开头文件 `gbcore/gb_device.h`）通过 `gb_device_create()` 创建协议栈并绑定生成的产品代码；开发者只需在 `product_impl.c` 中实现 `impl/product_impl.h` 声明的读属性、写属性与执行方法。
- **传输层**：传输帧编解码、可靠传输（同步握手、分片、ACK、重传、重组、不可靠帧透传）。
- **安全会话**：明文/加密帧、MsgHeader 混淆、AES-CCM 加解密（12 字节会话 Nonce，与标准及 `gb-core-swift` 一致）、MsgID 重放检查。
- **设备端协议栈**：配置关联（PBKDF → PAKE → Attest → Provision）、ACL 查询/删除、会话建立/关闭、产品信息、本地模型分段查询、属性读写/定时写、动作调用/定时调用、属性上报、事件上报、心跳、配置关联窗口与恢复出厂。
- **示例设备**：调光照明、智能插座、温湿度传感器、电动窗帘，均由 JSON 物模型生成代码，示例只实现属性读写、动作与状态模拟。

## 目录结构

```
include/gbcore/        公开头文件（C API）
src/codec/             字节序、变长长度、TLV/TLV8、值编解码、CBOR
src/crypto/            SHA-256/HMAC/HKDF/PBKDF2、AES-CCM、P-256、SPAKE2+、凭据
src/model/             物模型定义与实例、约束校验、CBOR 编码
src/qr/                附录 E.1 配网二维码编解码
src/transport/         传输帧与可靠传输、安全会话帧
src/stack/             设备端服务编排（关联、会话、ACL、产品信息、业务）
src/device/             gb_device.c：生成设备入口（gb_server + TinySpec 生成产品代码）
src/platform/          跨平台平台适配与可选 UDP socket 模块
samples/               四个示例设备：model.json、生成代码 gen/（device/c + gb_model.c/.h）、手写 product_impl.c / main.c
tools/generate_samples.py  物模型 JSON → gb-device-generator 生成设备代码 + GB 模型表
gen.sh / gen.bat       重新生成示例代码的入口脚本（macOS/Linux 与 Windows）
site/                  GitHub Pages 静态站点：index.html（协议栈介绍与使用指南）与 qrcode.html / qrcode.js（浏览器本地生成二维码）
.github/workflows/     pages.yml：push 到 main 时部署 site/ 到 GitHub Pages
tests/                 CTest 测试套件（codec / crypto / transport / stack / device）
doc/DESIGN.md          架构与协议实现说明
doc/PORTING.md         RTOS / MCU（ESP32 等）移植指南
third_party/tiny-core  必需子模块（凭据 JSON 解析、TinySpec 分配器）
third_party/tiny-spec  必需子模块（TinySpec 产品框架；供 gbdevice 与示例生成代码使用）
```

## 依赖

- C99 编译器与 CMake ≥ 3.16。
- Git 子模块 `third_party/tiny-core`（构建必需；凭据 JSON 解析与 TinySpec 分配器）。若通过安装包或独立目录提供，可设置 `CMAKE_PREFIX_PATH` 查找 `tinycore`，或设置 `-DGB_TINYCORE_DIR=/path/to/tiny-core`。
- Git 子模块 `third_party/tiny-spec`（设备集成必需的 `gbdevice` 与生成代码依赖；底层 `gbcore` 库与 `gbudp` 不直接依赖它）。若通过安装包或独立目录提供，可设置 `CMAKE_PREFIX_PATH` 查找 `tinyspec 1.4`，或设置 `-DGB_TINYSPEC_DIR=/path/to/tiny-spec`。
- 重新生成示例代码需要 Node.js >= 18、`gb-device-generator`（`npm install -g gb-device-generator`，也可用 `--generator`、`$GB_DEVICE_GENERATOR` 或 PATH 指定；工作区中同级的 `../gb-device-generator/dist/cli.js` 也会自动使用）以及 Python 3（生成 `gb_model.c/.h`）；日常构建使用仓库中已提交的生成代码，无需安装这些工具。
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
| `GB_TINYSPEC_DIR` | 空（使用子模块） | 指定 tiny-spec 源码目录 |

安装后可通过 `find_package(gbcore)` 使用 `gbcore::gbcore`、`gbcore::device` 与可选的 `gbcore::udp`。

## 物模型 JSON 与代码生成

示例设备的物模型以 JSON 描述（如 `samples/lighting/model.json`），生成流程如下：

1. 编辑 `samples/<name>/model.json`。
2. 运行生成脚本：
   - macOS / Linux：`./gen.sh`（可带 `--only <name>` 只生成指定示例）
   - Windows：`gen.bat`（参数相同）
   - 也可以直接运行 `python3 tools/generate_samples.py [--only <name>]`。
3. 脚本执行两步生成：
   - 调用 `gb-device-generator --spec samples/<name>/model.json --role device --lang c --out samples/<name>/gen`，直接使用原始物模型生成 TinySpec 产品代码到 `samples/<name>/gen/device/c/`（产品工厂 `Product_Create`、处理器、`impl/product_impl.h` 契约、事件/动作结果封装）。生成器原生支持 GB 格式与约束（`scaled16/32` 与 `Property_SetScale`、`bitmask8/16`、`uint8_array`、`timed-write`、`argument`/`scene` 与事件参数等），不需要再清理或映射模型。
   - 从同一个 `model.json` 生成保留完整 GB 元数据（格式、访问位、缩放、范围、值列表、单位、动作/事件参数）的 `gen/gb_model.c/.h`，供 `gb_server` 与 `gb_device` 使用。
4. 实现 `gen/device/c/impl/product_impl.h` 中声明的属性 getter/setter 与动作函数（参考各示例的 `product_impl.c`）；这是开发者唯一需要编写的设备业务代码。局部状态变化用 `gb_device_notify_property()` 上报，事件使用生成的事件函数（如 `event_3_1_overheat_protection()`）。
5. `main.c` 只需把生成的 GB 模型工厂（`gb_sample_model_<name>()`）、产品工厂（`Product_Create`）与网络收发回调传给 `gb_device_create()`，并提供 `setup` / `tick` 回调。

生成代码随仓库提交，构建和运行示例不需要 Node.js、`gb-device-generator` 或 Python；修改物模型后重新运行生成脚本并连同 `gen/` 一起提交。`gb_device` 通过 TinySpec 属性读写、动作调用、事件通知和属性变化通知完成两套模型的转换，不依赖 `gbudp`。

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
--no-timed          关闭定时命令校验
--no-auto-report    关闭属性变化自动上报
--verbose           输出调试日志与周期状态
--help              显示帮助
```

启动 banner 会打印物模型、DID、地址、口令、`QR payload` 与 `QR link`。`QR link` 指向 `qrcode.html` 并携带 URL 编码后的附录 E.1 payload；交互式终端会额外输出 OSC 8 可点击链接。点击链接后由浏览器本地生成可扫描的二维码，页面同时支持 `?data=` 与 `#data=` 两种参数形式。自动探测多网卡地址可能选错，需确保 `--host` 是控制端可访问的局域网地址（`127.0.0.1` 会在 banner 中提示）。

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

各示例目录结构一致：`model.json` 为物模型源文件，`gen/` 为生成代码，`product_impl.c` 实现生成的属性/动作契约与设备状态，`main.c` 仅装配模型、产品工厂与回调。共享运行器通过 `gb_device_create()` 一次性创建服务器与生成设备，调用 `setup`、同步初始属性，再把 `gb_device *` 传给 `tick` 回调；退出时调用 `gb_device_destroy()` 同时释放服务器。启动时还会打印附录 E.1 配网二维码网页链接，点击后在浏览器中显示二维码。

无凭据模式下协议栈仍可完成普通关联与会话，但不会响应证书链签名（Attestation）；传入 `--credentials` 后启用。

## 集成方式

gb-core 只保留一条设备集成路径：**model.json → 生成设备代码 → 实现读属性 / 写属性 / 执行方法**。设备应用不需要手写 `gb_model_def`，也不需要自行注册属性钩子或动作处理器。

1. 编写 `model.json`，运行 `./gen.sh`（Windows 用 `gen.bat`）生成 `gen/device/c/` 与 `gen/gb_model.c/.h`。
2. 在 `product_impl.c` 中实现 `gen/device/c/impl/product_impl.h` 声明的 getter、setter 与 `invoke_*` 动作函数。
3. 在应用入口调用 `gb_device_create()` 一次性创建 GB server 并绑定生成产品代码，通过 `gb_device_server()` 驱动收包与定时器。

```c
#include "gbcore/gb_device.h"
#include "gb_model.h"              /* 生成：gb_sample_model_my_device() */
#include "product/ProductCreate.h" /* 生成：Product_Create */
#include "impl/product_impl.h"    /* 生成：需要实现的读/写/动作契约 */

static void send_datagram(void *user, const gb_peer *to,
                          const uint8_t *data, size_t len)
{
    /* 通过 UDP / lwIP / 串口网关发送到 to。 */
}

const gb_model_def *model = gb_sample_model_my_device();
gb_server_config config;
gb_server_config_init_from_model(&config, model, "My Device");

/* 创建设备（协议栈 + 生成产品代码）；device 拥有 server。 */
gb_device *device = gb_device_create(
    &config, model, Product_Create, my_ctx, send_datagram);
if (!device) { /* 处理失败 */ }
gb_server *server = gb_device_server(device);

/* 初始化应用状态后同步初始属性（不触发上报）。 */
gb_device_sync_properties(device);

/* 收到任意 UDP 报文时： */
gb_server_handle_datagram(server, &from_peer, data, len);

/* 周期性推进定时器（建议 10 ms 左右）： */
gb_server_tick(server, gb_platform_monotonic_ms());

/* 本地状态变化时按属性上报： */
gb_device_notify_property(device, 2, 1);

/* 生成的事件函数： */
(void)event_3_1_overheat_protection(gb_device_product(device));

/* 退出时销毁 device（同时销毁其拥有的 server）： */
gb_device_destroy(device);
```

`gb_device_create()` 自动完成属性读写、动作与事件的绑定：远端读属性走生成的 `onGet`、写属性走 `onSet`、动作调用走生成的 `invoke_*`；TinySpec 的 `properties-changed` / `event-occurred` 通知再转回 GB 属性更新与事件上报。`gb_server_create()`、`gb_server_set_property_hooks()`、`gb_server_set_action_handler()`、`gb_model_*` 等底层接口仅供 gbdevice 内部与协议测试使用，不是应用集成接口。完整示例见 `samples/`。

## 文档

- [doc/DESIGN.md](doc/DESIGN.md)：模块划分、协议分层、状态机与实现要点。
- [doc/PORTING.md](doc/PORTING.md)：平台适配、ESP32 / RTOS / MCU 集成、资源与裁减建议。
- [AGENTS.md](AGENTS.md)：仓库约束、物模型生成流程与开发约定。

## 规范参考

实现依据 GB/T 46456 第 1 部分（局域网接入要求）与第 4 部分物模型相关约定，设备模型描述与凭据格式以本仓库代码及 `third_party/tiny-spec` 参考为准。
