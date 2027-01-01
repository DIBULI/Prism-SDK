# Prism SDK 1.4.2 package and compatibility

The distribution contains public headers, compiled libraries, examples and
documentation. Device firmware is distributed separately.

## Compatibility

- Host and RK-local libraries require Agent **1.4.2** and target **1.4.2** upgrades.
- Only the separate libraries under `runtime/viewer` negotiate older peers for migration. The ROS distribution uses the standard library.
- Sensor Board **0.5.4** has separate images for 413GSV0 and 413GSV0-Mono. Use **0.5.5** for 415RSV0.
- This 1.4.2 build recognizes Mono in DeviceInfo v5 (model ID 5). Update both headers and binaries when replacing an earlier 1.4.2 SDK.
- LiDAR discovery extension **1** is additive.
- Runtime API: **19** (DeviceInfo model field). Network extension: **4** (plain TCP,
  token equals Web login password). Profile/live-exposure extension: **1**.
  Native camera-control, RTK-module control, raw dataset, LiDAR power and speed extensions: **1**.
- Update headers and libraries together and rebuild consumers. A matching version
  number alone does not establish that an older device has every current feature.

## Platforms

- Linux x64/ARM64: glibc 2.31+ baseline. Shared Host libraries need libusb and
  system C/C++ runtimes; static-link dependencies are described in the setup guide.
- RK-local: Linux ARM64 static library with PIC; pthreads/dl and system C/C++
  runtimes are required. Do not link Host and RK-local static libraries together.
- macOS: Apple Silicon, macOS 13+, bundled libusb. No Intel package.
- Windows: x64/MSVC, Windows 10/11.

## Package verification

`SHA256SUMS` verifies the distributed files; Release archives also have download
checksums. Per-platform `PROVENANCE.txt` records public compatibility information.
The four Host SDKs and RK-local SDK were built from one source revision. Use the matching public headers and libraries. See the [1.4.2 notes](docs/release-notes/v1.4.2.md).

## Historical release details

These entries describe earlier SDK builds. Use the compatibility rules above for 1.4.2.

The 1.4.0 update rebuilds all four platform libraries from the same source
revision (recorded in each PROVENANCE.txt), with native RAW8 and canonical model
names 415RSV0, 413GSV0 and 21312V0. Wire model IDs are unchanged.
Headers and all platform libraries are updated together, including raw GNSS
reading and LiDAR speed control. Installing this SDK does not upgrade device
firmware or restart devices. Platform builds and package checks are separate
from physical-hardware validation.

The update retains earlier 415RSV0 image-envelope support and adds 21312V0
4096×3072 RAW8 decoding. Rebuild Viewer and other consumers with matching headers
and libraries; renaming an older SDK binary does not upgrade it.

## Heading interface update (2026-11-17)

`gnss_heading.hpp` and the shared GNSS display model add header-only parsing
of UNIHEADINGA through the existing GNSS observation API. This additive update
uses the 1.4.0 runtime libraries already in this package; their recorded build
provenance remains unchanged. No transport command, exported symbol or runtime
table changes. Rebuild consumers with the updated headers.

The Agent must include the heading observation patch from source revision
`66235007f241c34eb0848dc94bb06d0c5803f82b`; older Agents may omit heading
observations even when raw GNSS forwarding works. Live Agent reporting was
verified on 413GSV0 with RTK Module 1.0.3 and Sensor Board 0.5.3. This establishes
transport and parser behavior, not antenna calibration or fixed-heading accuracy.

[Setup](docs/getting-started/README.md) · [API differences](docs/reference/rk-local.md)

## Exposure group update (2026-11-18)

All four Host runtimes and the ARM64 RK-local library are rebuilt together
for the additive 21312V0 exposure-group API. The per-platform provenance records
the exact source revision and build run. Group 0 controls cam0/cam3; group 1
controls cam1/cam2, with independent targets and bounds and a 28x RAW gain cap.
Matching Agent and Sensor Board profile descriptor version 5 are required.
See [camera controls](docs/guides/camera.md#21312v0-exposure-groups).

## Upgrade file path repair

All Host runtimes read system upgrade package paths as UTF-8, including Chinese
directories and filenames on Windows. File-open and size errors are reported
separately. Package validation and size limits are unchanged. Use the matching
updated Viewer 1.4.0 to receive this repair; device firmware alone cannot change
how a desktop application opens a local file.

Full system upgrades accept supported Agent 1.3.0 / 1.3.1 / 1.4.0 targets,
including using SDK/Viewer 1.4.0 to update a 1.3.0 device to 1.3.1. USB,
network and RK-local use the same target compatibility rule. Restart checks
remain mandatory: the exact target version, changed process and successful
transaction receipt must be verified. Unknown full-package target versions
and disabled restart verification are rejected before writing.

The optional device-log extension exports bounded current/previous-boot service
and kernel diagnostics as ZIP. Requires Agent 1.4.0+ with the extension and an
idle capture state. Uses the existing USB/network connection, with no SSH,
automatic STOP or device-file deletion. See [device logs](docs/guides/device-logs.md).

## 1.4.1 compatible upgrades

All Host runtimes and the RK-local library are rebuilt from the same source.
The 1.4.1 SDK accepts supported 1.3.0, 1.3.1, 1.4.0 and 1.4.1 full-package
targets and retains legacy HELLO negotiation. Exact target version, process
change and transaction completion are still checked after installation.
The Runtime API is unchanged; use the matching headers and libraries.
