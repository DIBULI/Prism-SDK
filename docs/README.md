# Prism SDK documentation

[简体中文](README.zh-CN.md) · [Repository overview](../README.md)

[1.4.2 release summary](release-notes/v1.4.2.md)
[1.4.1 release summary](release-notes/v1.4.1.md)
[Previous 1.3.1 update](release-notes/v1.3.1.md)

[1.3.0 release summary](release-notes/v1.3.0.md)

Current baseline: **SDK / Agent 1.4.2**, **413GSV0 and 413GSV0-Mono model-specific Sensor Board 0.5.4 / 415RSV0 Sensor Board 0.5.5** (other models require their own matched firmware). Use matching
headers and libraries. Commands in these guides run from the SDK repository root
unless stated otherwise.

## 1. Start here

- [Install, link, connect and make your first query](getting-started/README.md)
  · [中文](getting-started/README.zh-CN.md)
- Running directly on RK? Start with [RK-local setup and Host differences](reference/rk-local.md).
- [Build and run the examples](examples/README.md) before integrating a feature.

## 2. API reference

| Client | Reference | Transport |
| --- | --- | --- |
| Host `prism::Client` | [Host API](reference/host.md) · [中文](reference/host.zh-CN.md) | USB or plaintext TCP on Linux, macOS and Windows |
| RK-local `prism::rklocal::Client` | [RK-local API and differences](reference/rk-local.md) · [中文](reference/rk-local.zh-CN.md) | Local Agent socket on RK |

Shared method names do not imply identical clock inputs, capture ownership,
queues or binary ABI. Read the RK-local differences before substituting clients.
The public [headers](../include/prism/) define signatures; feature guides below
collect operational constraints and related examples in one place.

## 3. Feature guides

| Task | One place to read | Language |
| --- | --- | --- |
| Camera exposure, gain, limits and unified auto-exposure | [Camera](guides/camera.md) | EN |
| Device model, plaintext TCP network, independent lossless RAW8 | [Network and RAW8](guides/network-raw.md) | EN / 中文 |
| Receiver results, sky data, CORS accounts, RTK start/stop, versions and diagnostics | [GNSS / RTK](guides/gnss-rtk.md) | EN / 中文 sections |
| UTC validity, manual time-setting and persistent input/output/RTK modes | [Time synchronization](guides/time-sync.md) | EN / 中文 sections |
| LiDAR capture, hardware standby/wake, MID line and XT32 point time | [LiDAR](guides/lidar.md) | EN |
| Missing sensor streams and partial camera sets | [Independent streams](guides/stream-resilience.md) | EN |
| List and download original datasets over USB or RK-local | [Raw datasets](guides/datasets.md) | 中文 / EN notes |
| Inspect and apply a combined Agent + Sensor Board update | [Firmware update](guides/firmware-update.md) | EN |

## 4. Examples

- [Runnable programs and build commands](examples/README.md) · [中文](examples/README.zh-CN.md)
- [Per-interface code cookbook](examples/interfaces.md) · [中文](examples/interfaces.zh-CN.md)
- [Example source directory](../examples/) — usage comments remain in English.

## 5. Release and package information

- [v1.3.0 release notes](update/v1.3.0.md) · [中文](update/v1.3.0.zh-CN.md)
- [1.2.x → 1.3.0 API changes and migration](update/v1.3.0-api-changes.md)
- [Continuous exposure rows](update/v1.3.0-live-rows.md)
- [Network authentication with the Web password](update/v1.3.0-network-web-password.md)
- [v1.2.0 release notes](update/v1.2.0.md) · [中文](update/v1.2.0.zh-CN.md)
- [Package compatibility](../ORIGIN.md) · [Package checksums](../SHA256SUMS)

## Documentation layout

`getting-started/` is the first-use path; `reference/` describes clients;
`guides/` groups features; `examples/` explains runnable code; `update/` keeps
release history. Add new details to the relevant feature guide rather than
creating another top-level one-feature document. Keep both indexes and all links
in sync when moving a page.

Run `python3 scripts/check_docs.py` to validate local links, section anchors and
index coverage. It also runs as part of `scripts/test_all_examples.py --verify-only`.
