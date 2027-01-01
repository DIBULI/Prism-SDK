#pragma once
#include "prism/usb/network.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "prism/usb/common.hpp"
#include "prism/usb/configuration.hpp"
#include "prism/usb/device_info.hpp"
#include "prism/usb/datasets.hpp"
#include "prism/usb/device_logs.hpp"
#include "prism/usb/lidar_discovery.hpp"
#include "prism/usb/exposure.hpp"
#include "prism/usb/camera_control.hpp"
#include "prism/usb/gnss_timing.hpp"
#include "prism/usb/gnss_reception.hpp"
#include "prism/usb/gnss_observation.hpp"
#include "prism/usb/gnss_raw.hpp"
#include "prism/usb/rtk.hpp"
#include "prism/usb/telemetry.hpp"
#include "prism/usb/lidar_power.hpp"
#include "prism/usb/lidar_speed.hpp"
#include "prism/usb/time_sync.hpp"
#include "prism/usb/timesync_port.hpp"
#include "prism/usb/update.hpp"
#include "prism/usb/wifi.hpp"

namespace prism {

class Client {
 public:
  Client();
  ~Client();

  Client(const Client&) = delete;
  Client& operator=(const Client&) = delete;
  Client(Client&&) noexcept;
  Client& operator=(Client&&) noexcept;

  static std::vector<DeviceInfo> enumerate(uint16_t vid = kDefaultVid,
                                           uint16_t pid = kDefaultPid);
  static Client openFirst(uint16_t vid = kDefaultVid, uint16_t pid = kDefaultPid);
  static Client open(const DeviceInfo& device);
  static Client openNetwork(const NetworkOptions& options);
  void openNetworkDevice(const NetworkOptions& options);
  bool isNetwork() const;
  uint32_t networkCameraMaxFps() const; // Negotiated 10/20; 0 for USB/closed.

  // Explicit device lifecycle for applications that keep one Client object.
  // The static factories provide the same strict version-checked lifecycle.
  void openFirstDevice(uint16_t vid = kDefaultVid, uint16_t pid = kDefaultPid);
  void openDevice(const DeviceInfo& device);
  void closeDevice();

  bool isOpen() const;
  std::wstring path() const;
  std::wstring serialNumber() const;
  void close();
  void setKeepaliveEnabled(
      bool enabled, uint32_t interval_ms = kDefaultKeepaliveIntervalMs);
  bool keepaliveEnabled() const;

  HelloInfo hello();
  // Returns a fresh device status snapshot. Unlike heartbeat, this contains
  // device status and can be queried while camera/IMU streams are active.
  // device_model uses cached Agent identity (v5); legacy v4 returns Unknown.
  DeviceInfo deviceInfo();
  DeviceVersions deviceVersions();
  TimeInfo boardTime();
  // Estimates the device-minus-host wall-clock offset using the four NTP
  // timestamps. This never changes either system clock. It is intentionally
  // rejected while a video, IMU, or LiDAR transfer is active.
  NtpTimeSyncResult synchronizeTimeNtpLike(
      uint32_t sample_count = 12, uint32_t timeout_ms = 1000);
  // Makes the host wall clock authoritative for RK CLOCK_REALTIME, writes the
  // corrected UTC value to the RK hardware clock, then remeasures the offset.
  // The operation is rejected while video, IMU, or LiDAR transfer is active.
  SystemTimeSyncResult synchronizeSystemTime(
      uint32_t sample_count = 12,
      uint32_t verification_sample_count = 6,
      uint32_t timeout_ms = 1000);
  bool streamTransferActive() const noexcept;
  uint64_t ping();
  // Original recorded files only, no ROS conversion. Idle-only, read-only;
  // all requests use the existing USB connection, never HTTP or shell commands.
  std::vector<RecordedDataset> recordedDatasets();
  // Read-only, idle-only. Uses the current USB/network connection. Requires
  // Agent's optional log extension; no SSH/HTTP, STOP, power change or deletion.
  // At most 4 MiB of recent current/previous-boot service/kernel text, compressed
  // on this computer. Old Agent reports unsupported; connection remains usable.
  DeviceLogArchive deviceLogArchive(const DeviceLogProgress& progress = {},
                                    const DeviceLogCancel& cancel = {});
  RecordedDatasetManifest recordedDatasetFiles(const std::string& dataset);
  RecordedDatasetChunk readRecordedDatasetFile(const std::string& dataset,
      const RecordedDatasetFile& file, uint64_t offset,
      uint32_t max_bytes = kRecordedDatasetChunkBytes);
  // Fresh child directory under parent. Returns its path after all bytes and
  // final manifest match; failure/cancel keeps a .partial directory. Does not
  // overwrite local data or delete/modify RK files. Serialize Client I/O.
  std::string downloadRecordedDataset(const std::string& dataset, const std::string& parent,
      const DatasetProgress& progress = {}, const DatasetCancel& cancel = {});
  NetworkInfo networkInfo();
  // WiFi hotspot control shares the USB receive endpoint with live streams.
  // Both calls are therefore rejected while any streaming transfer is active.
  WifiHotspotStatus wifiHotspotStatus();
  WifiHotspotStatus setWifiHotspotEnabled(bool enabled);

  // Persistent device configuration. Rate writes are idle-only and are
  // atomically stored by the agent under /var/lib/prism.
  DeviceConfiguration deviceConfiguration();
  DeviceConfiguration saveDeviceConfiguration(
      const DeviceConfiguration& configuration,
      uint32_t field_mask = kDeviceConfigFieldAll);

  // Persistent external TimeSync connector direction. Hardware always resets
  // to GnssInput/high-Z; the agent restores the manually persisted mode.
  TimeSyncPortStatus timeSyncPortStatus();
  TimeSyncRtkStatus timeSyncRtkStatus();
  TimeSyncRtkVersions timeSyncRtkVersions();
  TimeSyncCorsStatus timeSyncCorsConfiguration();
  // Saves on RK, then Agent applies automatically when the module is ready.
  // Successful persistence does not imply module application or CORS connection.
  TimeSyncCorsStatus saveTimeSyncCorsConfiguration(const TimeSyncCorsConfiguration& configuration);
  // Confirm the receiver's terminal control state, not merely an ACK. Running
  // is not a guarantee of FLOAT/FIX or CORS connectivity. Never retry writes.
  TimeSyncRtkStatus startRtk(const RtkStartOptions& options = {});
  TimeSyncRtkStatus stopRtk(uint32_t timeout_ms = 20000);
  TimeSyncPortStatus setTimeSyncPortMode(TimeSyncPortMode mode);
  // Latest sensor-board association between the time-bearing GNSS report and
  // external PPS. Fresh input-mode offsets are constrained to 0..800 ms;
  // negative offsets explicitly mean PPS advanced before a new report.
  GnssTimingStatus gnssTimingStatus();
  // Independent UART/NMEA diagnostics; does not change GnssTimingStatus.
  GnssReceptionStatus gnssReceptionStatus();
  // Independent cursor, no stream ownership, no CORS/GNSS configuration writes.
  GnssObservations gnssObservations(uint64_t cursor=0, uint64_t session=0);
  GnssRawBatch gnssRaw(uint64_t cursor=0, uint64_t session=0);

  // Runtime-only exposure control. These values are not persisted and may be
  // read or changed while acquisition is active. Automatic exposure uses one
  // target brightness shared by all four cameras; manual exposure time is
  // independent for each camera.
  ExposureConfiguration cameraExposure();
  ExposureGroupConfiguration cameraExposureGroup(uint8_t group);
  ExposureGroupConfiguration setCameraExposureGroup(const ExposureGroupConfiguration& configuration);
  // Matched415RSV0 idle-only, synchronous RAM staging; never touches I2C or
  // starts/stops capture. Exact idle epoch/revision CAS, no persistence.
  // Any failed/uncertain reply requires close/reopen and a fresh GET; never
  // replay a mutation. Serialize with START/STOP on the owning client thread.
  CameraControlIdleStatus cameraControlIdle();
  CameraControlIdleStatus stageCameraControlIdle(const CameraControlIdleStatus&,
      const std::array<CameraRowGainConfig,4>&);
  // Matched415RSV0 live controller. Call on the acquisition thread; each begin
  // writes ONLY one request, never receives, drains or pauses capture. Keep
  // readFrame/decode/ACK running and feed frames to finishCameraControl.
  // No automatic retry, transition labels or RAW suppression. A timeout is
  // unconfirmed: keep receiving for the late reply; partial writes/invalid
  // replies require close. SET replies mean accepted, NOT actual exposure.
  uint32_t beginCameraControlGet();
  uint32_t beginCameraControlSet(const CameraControlStatus& current,
      const std::array<CameraRowGainConfig,4>& requested);
  bool finishCameraControl(const Frame&,CameraControlStatus&);
  bool cameraControlPending() const noexcept;
  // 415RSV0-only integer-row live request. Send once; returns without reading or
  // waiting for sensor application. One outstanding request per connection.
  // Continue readFrame/full decoding/sendVideoAck/IMU ingestion normally and
  // pass every returned Frame to finishLiveExposureRows. No transition labels,
  // STOP/start or frame suppression. Serialize calls on the acquisition thread.
  // Allow 10s for four cameras. Timeout is UNCONFIRMED: keep receiving, never
  // retry automatically; a late matching response may still complete it.
  uint32_t beginLiveExposureRows(uint8_t camera_mask, const std::array<uint16_t,4>& rows);
  bool finishLiveExposureRows(const Frame&, ExposureConfiguration& applied);
  bool liveExposureRowsPending() const noexcept;
  ExposureConfiguration setExposureConfiguration(
      const ExposureConfiguration& configuration,
      uint32_t field_mask = kExposureFieldAll);
  ExposureConfiguration setAutoExposureTargetBrightness(
      uint8_t target_brightness);
  ExposureConfiguration setCameraExposure(
      uint8_t camera_index,
      const CameraExposureConfiguration& exposure);
  ExposureLimits cameraExposureLimits();
  ExposureLimits setCameraExposureLimits(
      const ExposureLimits& limits,
      uint32_t field_mask = kExposureLimitsFieldAll);

  // Camera and IMU share one aggregate capture session. Video start enables
  // both paths; startImu confirms the IMU selection/rate for that session.
  // Network sessions cap camera delivery at20 FPS wired or10 FPS Wi-Fi. fps=0 resolves the
  // saved default on the Agent before capping; persistent/USB rates are intact.
  VideoStatus startVideo1280x1024(uint32_t fps = 0);
  VideoStatus startProfileVideo(uint32_t fps = 0);
  VideoStatus startProfileVideoGpu(uint32_t fps = 0);
  // Native RAW8/GPU profile capture (options=7). Missing cameras do not block
  // healthy lanes. No-argument entry stays
  // at 1 FPS for binary/source compatibility. Explicit 2 needs capable firmware.
  // Does not change persistent configuration. Mixed 21312V0 uses
  // startProfileVideoGpu (options=3); 413GSV0 and 413GSV0-Mono use options=0.
  VideoStatus startPrism415rsv0Video();
  VideoStatus startPrism415rsv0Video(uint32_t fps);
  // Either stop method stops both Camera and IMU acquisition.
  void stopVideo();
  // Process original tail events on the calling thread while awaiting STOP.
  // Handler must not reenter Client. Deadline/queue/decode failures require
  // closing the connection; no automatic STOP retry or capture restart.
  void stopVideo(const std::function<void(const Frame&)>& tail);
  ImuStreamStatus startImu(uint32_t sensor_count = 2,
                           uint32_t nominal_rate_hz = 0);
  ImuStreamStatus stopImu();
  ImuStreamStatus stopImu(const std::function<void(const Frame&)>& tail);
  void sendVideoAck(uint32_t last_frame_id);

  // The model is intentionally mandatory: Mid-360, Mid-360S and Mid-360L use separate
  // SDK2 configuration schemas and the Agent never guesses from discovery.
  LidarStatus startLidar(LidarModel model);
  LidarStatus stopLidar();
  LidarStatus lidarStatus();
  // Independent hardware control, NOT capture start/stop. All streams must be
  // stopped explicitly first. Wake does not start SDK reception; no persistence.
  LidarPowerStatus lidarPowerStatus(LidarModel model,uint32_t timeout_ms=3000) {
    return detail::lidarPowerCommand(*this,model,0,timeout_ms);
  }
  LidarSpeedStatus lidarSpeedStatus(LidarModel model,uint32_t timeout_ms=3000) {
    return detail::lidarSpeedCommand(*this,model,0,timeout_ms);
  }
  LidarSpeedStatus setLidarSpeedMode(LidarModel model,LidarSpeedMode mode,uint32_t timeout_ms=5000) {
    if(mode!=LidarSpeedMode::Normal && mode!=LidarSpeedMode::Low)
      throw std::invalid_argument("select Normal or Low motor speed");
    return detail::lidarSpeedCommand(*this,model,static_cast<uint8_t>(mode),timeout_ms);
  }
  LidarPowerStatus setLidarStandby(LidarModel model,bool standby,uint32_t timeout_ms=10000) {
    return detail::lidarPowerCommand(*this,model,standby?2:1,timeout_ms);
  }
  LidarNetworkStatus lidarNetworkStatus();
  LidarNetworkStatus saveLidarNetworkConfiguration(
      const LidarNetworkConfiguration& configuration);
  LidarNetworkStatus probeLidarNetwork();
  // Idle only. Searches on the device's end0 without applying any setting.
  LidarDiscovery discoverLidars();

  // Streams RTCM correction bytes received by the Host application from its
  // CORS service directly to the RK-side RTK solver. These bytes are never
  // forwarded to the SensorBoard or UM960.
  RtkCorrectionStatus beginRtkCorrections();
  RtkCorrectionStatus sendRtkCorrections(
      const uint8_t* data, size_t size, uint32_t timeout_ms = 3000);
  RtkCorrectionStatus sendRtkCorrections(
      const std::vector<uint8_t>& data, uint32_t timeout_ms = 3000);
  RtkCorrectionStatus endRtkCorrections();
  RtkCorrectionStatus rtkCorrectionStatus();
  // Streams complete, CRC-validated RTCM3 frames from the rover receiver;
  // NMEA and other receiver output are excluded.
  RoverRtcmStatus startRoverRtcm();
  RoverRtcmStatus stopRoverRtcm();

  // A read timeout preserves an incomplete USB frame for the next readFrame
  // or command call. Serialize Client reads/commands; ambiguous I/O requires close.
  Frame readFrame(uint32_t timeout_ms = 3000);
  Frame command(FrameType type, const std::vector<uint8_t>& payload = {},
                uint32_t timeout_ms = 3000);

  // System upgrades are package-only. A valid ZIP always contains both the
  // RK agent and sensor-board BOOT.BIN. For standalone Agent-managed board
  // maintenance, use startSensorBoardUpdate() below.
  SystemUpgradeResult upgradeSystem(
      const std::string& package_path,
      const UpgradeOptions& options = {},
      const std::function<void(const SystemUpgradeProgress&)>& progress = {});
  // Starts an Agent-owned, connection-independent task; does not wait for Flash.
  SensorBoardUpdateJob startSensorBoardUpdate(const std::string& image_path,
      const SensorBoardUpdateOptions& options = {});
  SensorBoardUpdateJob sensorBoardUpdateStatus(uint64_t task_id = 0);

 private:
  Frame commandDraining(FrameType stop, const std::function<void(const Frame&)>& tail);
  VideoStatus startVideoWithOptions(uint32_t fps, uint32_t options);
  UpgradeStatus upgradeAgentImage(
      const std::vector<uint8_t>& image,
      const UpgradeOptions& options,
      const std::function<void(const UpgradeStatus&)>& progress, bool full_package = false);
  SensorBoardUpgradeStatus upgradeSensorBoardImage(
      const std::vector<uint8_t>& image,
      const UpgradeOptions& options,
      const std::function<void(const SensorBoardUpgradeStatus&)>& progress);
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace prism
