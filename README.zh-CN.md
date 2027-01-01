# Prism SDK 1.4.2

**分层许可：**公开头文件、示例和集成文件采用 Apache-2.0；
SDK 核心库保持闭源；允许随应用分发未修改的二进制并保留版权及许可，
具体以[SDK 二进制许可](licenses/Prism-SDK-Binary-LICENSE.txt)为准。详见[许可范围](LICENSE)、
[Apache-2.0 正文](licenses/Apache-2.0.txt)与[第三方声明](THIRD_PARTY_NOTICES.md)。

[English](README.md) · [接口文档](docs/README.zh-CN.md)

本仓库发布 Host SDK 和 RK-local C++17 SDK 的公共头文件、编译好的库、
消费者示例及文档，不包含 SDK 实现源码或设备固件源码。

## 版本与兼容性

- Host SDK、RK-local SDK 与 Agent 须使用 **1.4.2**。升级旧设备请使用配套的 Viewer 1.4.2。
- 彩色 413GSV0 与黑白 413GSV0-Mono 使用各自的 **0.5.4** 传感板固件，415RSV0 使用 **0.5.5**。
- **413GSV0-Mono** 的型号编号为 5。四路黑白相机最短曝光 30 µs，彩色 413GSV0 仍为 50 µs。详见[曝光控制](docs/guides/camera.md)。
- 停止采集并启用雷达通信后，可用 `discoverLidars()` 搜索 Livox 雷达。[1.4.2 更新说明](docs/release-notes/v1.4.2.md)
- 413GSV0、415RSV0、21312V0 的型号编号保持不变。
  USB/RK-local 协议版本均为 **1**；验收范围见[兼容说明](ORIGIN.md)。
- 21312V0 的 cam0/3 使用 JPEG，cam1/2 使用4096×3072原生 RAW8。
- Windows Runtime API **19**，RTK-module 控制扩展版本 **1**。
- 头文件与库须同时更新，应用需要重新编译，不能混用旧库。

| 平台 | 发布文件 | 基线 |
| --- | --- | --- |
| Linux x64 / ARM64 | Host `.so`、`.a` | Ubuntu 20.04 ABI；CI 覆盖 20.04/22.04/24.04/26.04 |
| RK3576 Linux ARM64 | `libprism_rklocal_sdk.a` | RK-local C++ Client |
| macOS Apple Silicon | SDK 与 libusb `.dylib` | macOS 13 以上，不提供 Intel 包 |
| Windows x64 | SDK DLL，通过 Runtime API 加载 | MSVC 14.x、`/MD`，目标 Windows 10/11 |

Linux 动态库内嵌 OpenSSL，使用系统 libusb；Host 静态链接需要安装 libusb、
OpenSSL 开发包。RK-local 库内嵌其依赖，仅需 pthreads/dl 和系统 C/C++ 运行库。
`runtime/ros/` 是匹配的 SDK 安装前缀，不包含 ROS adapter 或 Docker 镜像。

## 1.4.2 主要功能

以下是本版本的累计功能，不仅是最近一次修复。

- USB 发现与连接、设备/版本/状态查询、参数配置及 Wi-Fi 热点管理。
- `DeviceInfo` 设备型号、有界异步 USB 接收，以及明文 TCP 网络连接。
- 独立无损 RAW8 图像组帧/解码和显式型号采集接口。
- 支持的设备可使用包含 Web、网络服务的完整应用升级包。
- 四路相机图像和元数据、IMU 采集与启停示例。
- 运行时曝光、模拟增益、限制范围及统一自动曝光。
- 显式校时，分别查询内部对齐与 UTC 授时状态。
- 部分相机帧和独立数据流：单路缺失不停止其余采集。
- USB/RK-local 原始数据集浏览和下载；SDK 不转换 ROS bag。
- 联合系统升级及独立 Sensor Board 后台维护。
- Host/RK-local 统一 CORS 配置、RTK 启停接口。
- 最新 TimeSync 模式、RTK-module 版本、4G 与控制状态诊断。
- 接收机原生 GNSS/RTK 报文、天空图和轨迹模型；不提供 Agent 内部 RTK 解算及旧 raw/smoothed 接口。
- GNSS 输入诊断、XT32、雷达 line 字段、相机元数据。
- [独立雷达待机/唤醒](docs/guides/lidar.md#standby-wake)，不改变采集启停行为，需配套当前 Agent。
- 详见[更新说明](docs/release-notes/v1.4.2.md)及[包兼容说明](ORIGIN.md)。

新增接口见[网络、型号与 RAW8 接入指南](docs/guides/network-raw.md)。
可选 RAW8 解码示例需要 Zstandard 开发库（Linux：`libzstd-dev`；macOS：`zstd`），
通过 `-DPRISM_SDK_BUILD_RAW8_EXAMPLE=ON` 启用；核心 SDK 和旧 JPEG 示例不依赖它。

## 编译示例

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Ubuntu/Debian 安装 `libusb-1.0-0-dev`；Host 静态链接还需 `libssl-dev`，
配置时添加 `-DPRISM_SDK_USE_STATIC=ON`。普通用户访问 USB 前安装权限规则：

```sh
sudo install -m 0644 runtime/ros/linux-x64/lib/udev/rules.d/99-prism-usb.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger
```

ARM64 使用同一规则，必要时重新插拔 USB。Windows 使用 DLL Runtime API，
macOS 使用包内两个 dylib。RK-local 编译命令为
`cmake -S rk-local-sdk -B build/rklocal`，详见[接口说明与差异](docs/reference/rk-local.zh-CN.md)。

连接客户端不会自动校时、采集或启动 CORS。保存账号与启动 RTK 是分开的操作；
启动前必须明确允许向已保存的 CORS 服务发送实时 GGA 位置。
Host 示例为 `prism-rtk-module-control --help`，顶层 ARM64 构建还提供
`prism-rklocal-rtk-module-control --help`。

连续读取定位结果用 `prism-rtk-position --seconds 60`，RK-local 对应
`prism-rklocal-rtk-position`。使用说明以英文保存在源码顶部：
[CORS 与启停](examples/gnss_rtk/rtk_module_control.cpp)、[连续读取结果](examples/gnss_rtk/rtk_position.cpp)。

所有接口说明集中在 [docs/](docs/README.zh-CN.md)。完整包验证：
`python3 scripts/test_all_examples.py --build-dir build-all-examples`。

415RSV0 四路共同组帧号见[触发分组接口说明](docs/update/v1.3.0-trigger-groups.md)。

[网口图像与 IMU 示例](examples/network/README.zh-CN.md) · [按功能浏览全部示例](examples/README.zh-CN.md)
