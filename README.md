# Prism SDK 1.4.2

See [415RSV0 shared trigger groups](docs/update/v1.3.0-trigger-groups.md) for the
matched Agent and header update used by grouped Viewer previews.

**Mixed licensing:** public headers, examples and integration files are
Apache-2.0; the SDK core libraries remain proprietary and closed-source.
Unmodified SDK binaries may be redistributed with applications under the
[SDK binary license](licenses/Prism-SDK-Binary-LICENSE.txt), retaining notices.
See [scope](LICENSE), [Apache-2.0](licenses/Apache-2.0.txt) and
[third-party notices](THIRD_PARTY_NOTICES.md).

[简体中文](README.zh-CN.md) · [API documentation](docs/README.md)

Binary distribution of the Host SDK and RK-local C++17 SDK. Includes public
headers, compiled libraries, consumer examples and documentation; no SDK
implementation or device firmware source is published here.

## Compatibility

- Match the Host SDK and RK-local SDK to **Agent 1.4.2**. Use Viewer 1.4.2 to upgrade older devices.
- Use the **0.5.4** Sensor Board image for your specific 413 model. The color and Mono images differ. Use **0.5.5** on 415RSV0.
- **413GSV0-Mono** reports model ID 5. Its four grayscale cameras support exposure times down to 30 µs. The color 413GSV0 retains its 50 µs minimum. [Camera controls](docs/guides/camera.md)
- Call `discoverLidars()` with streams stopped and LiDAR communication enabled to find Livox devices. [1.4.2 release notes](docs/release-notes/v1.4.2.md)
- Existing model IDs for **413GSV0**, **415RSV0** and **21312V0** are unchanged.
  USB and RK-local protocol **1**. See [compatibility](ORIGIN.md) for validation limits.
- 21312V0 uses JPEG on cam0/3 and 4096×3072 native RAW8 on cam1/2.
- Windows Runtime API **19**, RTK-module control extension **1**.
- Replace headers and libraries together and rebuild your application.

| Platform | Published libraries | Baseline |
| --- | --- | --- |
| Linux x64 / ARM64 | Host `.so` and `.a` | Ubuntu 20.04 ABI; tested by CI on 20.04/22.04/24.04/26.04 |
| RK3576 Linux ARM64 | `libprism_rklocal_sdk.a` | RK-local C++ Client |
| macOS Apple Silicon | SDK + bundled libusb `.dylib` | macOS 13+; no Intel package |
| Windows x64 | SDK DLL via Runtime API | MSVC 14.x, `/MD`, Windows 10/11 target |

Linux shared libraries embed OpenSSL and depend on system libusb-1.0. Static
Host linking additionally needs libusb and OpenSSL development libraries.
RK-local embeds its archive dependencies and needs pthreads/dl, not libusb.
`runtime/ros/linux-x64` and `runtime/ros/linux-arm64` are matching installed
Host SDK prefixes, not ROS adapter binaries or Docker images.

## What's included

The 1.4.2 distribution includes the following features.

- USB discovery, device/version/status queries, configuration and Wi-Fi hotspot management.
- Device model in `DeviceInfo`, bounded asynchronous USB reception, and plain TCP network connections.
- Independent lossless RAW8 image assembly/decoding and explicit profile capture.
- Full application update packages including Web and network services on capable devices.
- Four-camera image/metadata and IMU acquisition, stream control and capture examples.
- Runtime exposure, analog gain, limits and unified automatic exposure.
- Explicit clock synchronization and separate internal alignment / UTC status.
- Partial camera sets and independent streams: one missing source does not stop the others.
- Raw dataset browsing/download over USB and RK-local; no SDK bag conversion.
- Combined system upgrades and independent background Sensor Board maintenance.
- Unified Host/RK-local CORS configuration and RTK start/stop APIs.
- Current TimeSync modes, RTK-module firmware versions, 4G/control diagnostics.
- Receiver-native GNSS/RTK observations, sky/trajectory display helpers; no
  Agent-side RTK solver or retired raw/smoothed navigation interface.
- [Dual-antenna heading](docs/guides/gnss-rtk.md#dual-antenna-heading): heading,
  pitch, baseline and solution validity from receiver observations.
- GNSS input diagnostics, XT32 support, LiDAR line fields and camera metadata.
- [Independent LiDAR standby / wake](docs/guides/lidar.md#standby-wake) (requires the matching current Agent package).
- [Release notes](docs/release-notes/v1.4.2.md), [package compatibility](ORIGIN.md) and `SHA256SUMS`.

See [network, model and RAW8 integration](docs/guides/network-raw.md).
The optional RAW8 decoder needs the Zstandard development library; the core SDK
and existing JPEG examples do not. Enable its example with
`-DPRISM_SDK_BUILD_RAW8_EXAMPLE=ON` (Linux: `libzstd-dev`; macOS: `zstd`).

## Build consumer examples

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On Ubuntu/Debian install `libusb-1.0-0-dev`; static Host consumers also need
`libssl-dev` and `-DPRISM_SDK_USE_STATIC=ON`. Install the USB permission rule once:

```sh
sudo install -m 0644 runtime/ros/linux-x64/lib/udev/rules.d/99-prism-usb.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger
```

The same rule applies to ARM64. Replug USB if needed. Windows examples load
the adjacent DLL; do not directly link the Linux/macOS Client examples on Windows.
macOS examples use the two bundled dylibs without a Homebrew runtime dependency.

For RK-local build `cmake -S rk-local-sdk -B build/rklocal` on the RK, or use
the supplied ARM64 toolchain; see [RK-local API and differences](docs/reference/rk-local.md).

Opening a client does not set time, start acquisition or start CORS. CORS save
and RTK start are separate actions; starting requires explicit consent to send
live GGA. Use `prism-rtk-module-control --help` for the Host example and
`prism-rklocal-rtk-module-control --help` from the top-level ARM64 build.

Read continuous receiver positions with `prism-rtk-position --seconds 60`, or
`prism-rklocal-rtk-position` on RK. English usage instructions live in the source
comments of [RTK control](examples/gnss_rtk/rtk_module_control.cpp) and
[continuous positions](examples/gnss_rtk/rtk_position.cpp).

All usage guides are in [docs/](docs/README.md). Full package checks:
`python3 scripts/test_all_examples.py --build-dir build-all-examples`.

[Ethernet image and IMU example](examples/network/README.md) · [Browse examples by feature](examples/README.md)
