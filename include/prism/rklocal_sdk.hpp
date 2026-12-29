#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "prism/usb/gnss_timing.hpp"
#include "prism/usb/client.hpp"
#include "prism/usb/camera_control.hpp"
#include "prism/usb/streams.hpp"
#include "prism/usb/lidar_points.hpp"

namespace prism::rklocal {

// Shared with the Host SDK, not separately maintained look-alike structures.
using ::prism::GnssTimingStatus;
using ::prism::GnssReceptionStatus;
using ::prism::RtkCorrectionStatus;
inline constexpr const char* kDefaultSocketPath = "/run/prism/stream.sock";
inline constexpr std::size_t kCameraCount = 4;
inline constexpr uint32_t kWaitForever = UINT32_MAX;

// The captured data still failed. The raw reader remains available for a
// separate same-device idle check. This is never a successful STOP ACK.
class CancelledControlStop final : public std::runtime_error {
  friend class Client;
  CancelledControlStop():std::runtime_error("415 exposure/gain batch cancelled before STOP"){}
};

// Read-only capability query; does not acquire a capture session or infer
// support from product name/version. Setters continue to use Client APIs.
struct CameraExposureCapabilities {
  uint8_t profile002_mask = 0;
  bool ready = false;
  bool shared = false;
  bool manual_rows = false; // explicit v2: idle-only415RSV0, no AE or gain writes
};
CameraExposureCapabilities cameraExposureCapabilities(
    const std::string& control_socket="/run/prism/control.sock",uint32_t timeout_ms=1000);

// Concurrent read-only monitor: unlike Client::open, this does not occupy the
// single RK-local capture connection. Uses the same cursor/session/result model.
GnssObservations gnssObservations(uint64_t cursor=0, uint64_t session=0,
    const std::string& control_socket="/run/prism/control.sock", uint32_t timeout_ms=500);
GnssRawBatch gnssRaw(uint64_t cursor=0, uint64_t session=0,
    const std::string& control_socket="/run/prism/control.sock", uint32_t timeout_ms=500);

// Concurrent maintenance side channel; never opens the capture Client.
// Starting requires root on RK. Read-only status is available to local users.
SensorBoardUpdateJob startSensorBoardUpdate(const std::string& image_path,
    const SensorBoardUpdateOptions& options = {},
    const std::string& control_socket="/run/prism/control.sock");
SensorBoardUpdateJob sensorBoardUpdateStatus(uint64_t task_id=0,
    const std::string& control_socket="/run/prism/control.sock",uint32_t timeout_ms=1000);

enum class ErrorCode {
  InvalidArgument = -1, System = -2, Protocol = -3, Timeout = -4,
  Closed = -5, Busy = -6, Remote = -7, VersionMismatch = -8
};

class Error : public std::runtime_error {
 public:
  Error(ErrorCode code, const std::string& message);
  ErrorCode code() const noexcept { return code_; }
 private:
  ErrorCode code_;
};

struct ClientOptions {
  std::string socket_path = kDefaultSocketPath;
  uint32_t command_timeout_ms = 10000;
  uint32_t imu_queue_capacity = 8192;
  uint32_t frame_queue_capacity = 4;
  uint32_t raw_frame_queue_capacity = 256;
  uint32_t raw_frame_queue_bytes = 16u * 1024u * 1024u;
  bool raw_camera_imu_frames = false; // opt in to duplicate raw camera/IMU events
};

// Per-connection high water marks, including the last STOP acknowledgement
// wait. Bytes count queued payloads. Snapshot before close() clears the client.
struct RawQueueStats {
  std::size_t peak_events = 0, peak_bytes = 0;
  std::size_t stop_peak_events = 0, stop_peak_bytes = 0;
  std::string failure;
};

struct CaptureConfiguration {
  uint32_t camera_fps = 0;       // Agent setting, or 1..30.
  uint32_t imu_rate_hz = 0;      // Agent setting, or 800.
  uint32_t imu_sensor_count = 1; // 1 or 2; a second IMU is not required.
};

enum ImuFlag : uint16_t {
  FsyncEvent = 1u << 0, FsyncDelayValid = 1u << 1,
  SampleGap = 1u << 2, TimestampSynced = 1u << 7
};

struct ImuSample {
  uint8_t sensor_id = 0, format = 0;
  uint16_t flags = 0;
  uint32_t sample_id = 0;
  uint64_t timestamp_us = 0;
  std::array<int32_t, 3> accel_mg{}, gyro_mdps{};
  int32_t temp_milli_c = 0;
};

struct VideoMetadata {
  bool valid = false;
  uint8_t cameras = 0;
  uint32_t host_frame_id = 0, carrier_frame_id = 0;
  uint32_t carrier_width_bytes = 0, image_height_per_camera = 0;
  uint32_t meta_row_bytes = 0;
  uint64_t trigger_time_ns = 0;
  std::array<uint32_t, kCameraCount> exposure_us{};
  std::array<uint32_t, kCameraCount> analog_gain_x1024{}, digital_gain_x1024{};
  uint32_t meta_crc32 = 0;
};

// Ownership is transferred from the receive queue without copying JPEG bytes.
// The deleter is an implementation detail; applications never call free().
struct ImageBufferDeleter {
  void operator()(const uint8_t* data) const noexcept;
};
struct Image {
  uint8_t camera_id = 0, format = 0;
  uint16_t flags = 0;
  uint32_t width = 0, height = 0;
  uint64_t timestamp_us = 0;
  std::unique_ptr<const uint8_t, ImageBufferDeleter> data;
  uint32_t size = 0;
};
struct FrameSet {
  uint32_t frame_id = 0;
  uint64_t timestamp_us = 0;
  VideoMetadata metadata;
  std::array<Image, kCameraCount> image;
  // Missing/corrupt cameras are empty; never reuse a previous image.
  uint8_t cameraMask() const noexcept {
    uint8_t mask = 0;
    for (size_t i = 0; i < image.size(); ++i)
      if (image[i].data && image[i].size) mask |= static_cast<uint8_t>(1u << i);
    return mask;
  }
  bool complete() const noexcept { return cameraMask() == 0x0f; }
};

class Client {
 public:
  Client();
  ~Client();
  Client(const Client&) = delete;
  Client& operator=(const Client&) = delete;
  Client(Client&&) noexcept;
  Client& operator=(Client&&) noexcept;

  static const char* sdkVersion() noexcept;
  static Client open(const ClientOptions& options = {});
  void openDevice(const ClientOptions& options = {});
  bool isOpen() const noexcept; // Owns a connection; not a health probe.
  void close() noexcept;       // Best-effort aggregate stop, then release.
  void closeDevice() noexcept;
  std::wstring path() const;
  std::wstring serialNumber() const;

  // Always starts/stops camera AND IMU as one session.
  void startCapture(const CaptureConfiguration& configuration = {});
  void stopCapture();

  // Timeout/no data => nullopt. Transport/protocol/Agent failure => Error.
  // 0 is nonblocking; kWaitForever waits until data or disconnection.
  std::optional<ImuSample> readImu(uint32_t timeout_ms = 3000);
  // Can return a partial set after a newer frame or a bounded assembly timeout.
  // Check cameraMask()/image[i].size; missing metadata keeps timestamp_us=0.
  // A read timeout returns nullopt and does not stop any sensor stream.
  std::optional<FrameSet> readFrameSet(uint32_t timeout_ms = 3000);

  GnssTimingStatus gnssTimingStatus();
  GnssReceptionStatus gnssReceptionStatus();
  // Read-only asynchronous queries: match returned sequence and parse the
  // corresponding response from readFrame() on the capture reader.
  uint32_t beginGnssTimingStatus();
  uint32_t beginGnssReceptionStatus();
  uint32_t beginDeviceInformationRead(FrameType type);
  GnssObservations gnssObservations(uint64_t cursor=0, uint64_t session=0);
  GnssRawBatch gnssRaw(uint64_t cursor=0, uint64_t session=0);
  RtkCorrectionStatus rtkCorrectionStatus();
  RtkCorrectionStatus beginRtkCorrections();
  // Raw RTCM2.x/RTCM3 bytes, automatically split into <=16 KiB commands.
  // Each wire chunk uses timeout_ms, matching Host SDK; NTRIP is application-owned.
  RtkCorrectionStatus sendRtkCorrections(const uint8_t* data, std::size_t size,
                                          uint32_t timeout_ms = 3000);
  RtkCorrectionStatus sendRtkCorrections(const std::vector<uint8_t>& data,
                                          uint32_t timeout_ms = 3000);
  RtkCorrectionStatus endRtkCorrections();

  void setKeepaliveEnabled(bool enabled, uint32_t interval_ms = kDefaultKeepaliveIntervalMs);
  bool keepaliveEnabled() const;

  HelloInfo hello();
  DeviceInfo deviceInfo();
  DeviceVersions deviceVersions();
  TimeInfo boardTime();
  uint64_t ping();
  // Same read-only/raw-file contract as Host SDK, over the RK-local socket.
  std::vector<RecordedDataset> recordedDatasets();
  DeviceLogArchive deviceLogArchive(const DeviceLogProgress& progress = {},
                                    const DeviceLogCancel& cancel = {});
  RecordedDatasetManifest recordedDatasetFiles(const std::string& dataset);
  RecordedDatasetChunk readRecordedDatasetFile(const std::string& dataset,
      const RecordedDatasetFile& file, uint64_t offset,
      uint32_t max_bytes = kRecordedDatasetChunkBytes);
  std::string downloadRecordedDataset(const std::string& dataset, const std::string& parent,
      const DatasetProgress& progress = {}, const DatasetCancel& cancel = {});
  NetworkInfo networkInfo();
  DeviceConfiguration deviceConfiguration();
  DeviceConfiguration saveDeviceConfiguration(const DeviceConfiguration& configuration,
      uint32_t field_mask = kDeviceConfigFieldAll);
  ExposureConfiguration cameraExposure();
  ExposureGroupConfiguration cameraExposureGroup(uint8_t group);
  ExposureGroupConfiguration setCameraExposureGroup(const ExposureGroupConfiguration& configuration);
  // Idle-only desired RAM config, not sensor readback or persistent storage.
  // Exact CAS; failures require close/reopen plus fresh GET, no blind replay.
  CameraControlIdleStatus cameraControlIdle();
  CameraControlIdleStatus stageCameraControlIdle(const CameraControlIdleStatus&,
      const std::array<CameraRowGainConfig,4>&);
  // Matched descriptor4 only; the capture reader issues and finishes requests.
  // Accepted configuration is separate from observed RAW frame metadata.
  // No implicit STOP/START, receive/drain, transition flag or automatic retry.
  uint32_t beginCameraControlGet();
  uint32_t beginCameraControlSet(const CameraControlStatus& current,
      const std::array<CameraRowGainConfig,4>& requested);
  bool finishCameraControl(const Frame&,CameraControlStatus&);
  bool cameraControlPending() const noexcept;
  // Same nonblocking 415RSV0-only integer-row contract as prism::Client. Keep
  // consuming/ACKing all RAW and IMU frames. No automatic timeout retries.
  uint32_t beginLiveExposureRows(uint8_t camera_mask, const std::array<uint16_t,4>& rows);
  bool finishLiveExposureRows(const Frame&, ExposureConfiguration& applied);
  bool liveExposureRowsPending() const noexcept;
  ExposureConfiguration setExposureConfiguration(const ExposureConfiguration& configuration,
      uint32_t field_mask = kExposureFieldAll);
  ExposureConfiguration setAutoExposureTargetBrightness(uint8_t target_brightness);
  ExposureConfiguration setCameraExposure(uint8_t camera_index,
      const CameraExposureConfiguration& exposure);
  ExposureLimits cameraExposureLimits();
  ExposureLimits setCameraExposureLimits(const ExposureLimits& limits,
      uint32_t field_mask = kExposureLimitsFieldAll);
  TimeSyncPortStatus timeSyncPortStatus();
  TimeSyncRtkStatus timeSyncRtkStatus();
  TimeSyncRtkVersions timeSyncRtkVersions();
  TimeSyncCorsStatus timeSyncCorsConfiguration();
  // Same persistence/consent/confirmation semantics as Host Client.
  TimeSyncCorsStatus saveTimeSyncCorsConfiguration(const TimeSyncCorsConfiguration& configuration);
  TimeSyncRtkStatus startRtk(const RtkStartOptions& options = {});
  TimeSyncRtkStatus stopRtk(uint32_t timeout_ms = 20000);
  TimeSyncPortStatus setTimeSyncPortMode(TimeSyncPortMode mode);
  WifiHotspotStatus wifiHotspotStatus();
  WifiHotspotStatus setWifiHotspotEnabled(bool enabled);
  VideoStatus startVideo1280x1024(uint32_t fps = 0);
  // Native RAW8: four profile002 cameras, 1/2FPS, 5120x3072. No-arg uses 2FPS.
  // Requires GPU lossless encoding and an exact acknowledgement; no downgrade.
  // Requires raw_camera_imu_frames=true. Assemble and ACK independent transfers
  // through readFrame/sendVideoAck; the C four-JPEG assembler does not ACK them.
  // Queue overflow is an explicit error, never frame replacement.
  VideoStatus startPrism415rsv0Video();
  VideoStatus startPrism415rsv0Video(uint32_t fps);
  // Mixed profiles (21312V0), GPU-only RAW8 plus existing native JPEG cameras.
  // FPS=0 selects saved rate; otherwise acknowledgement must match exactly.
  VideoStatus startProfileVideoGpu(uint32_t fps = 0);
  // New 415RSV0 socket preview: Agent thumbnails, originals only for startup save
  // or requested recording. USB Viewer uses its separate full-RAW API.
  VideoStatus startPrism415rsv0Preview();
  uint32_t beginPrism415rsv0Recording(bool enabled);
  bool finishPrism415rsv0Recording(const Frame&, bool& enabled);
  bool prism415rsv0RecordingPending() const noexcept;
  // Close-record preserves the real 2FPS cadence. Only after all four RAW
  // tails are received and durable may the caller explicitly restore preview.
  // No automatic restore on close acknowledgement; no frame/IMU consumption
  // inside these asynchronous methods. Failures are sticky until teardown.
  uint32_t beginPrism415rsv0PreviewRestore(bool drained_and_synced);
  bool finishPrism415rsv0PreviewRestore(const Frame&);
  // Last observed source rate in milliFPS; zero while changing/failed/stopped.
  uint16_t prism415rsv0SourceMilliFps() const noexcept;
  ImuStreamStatus startImu(uint32_t sensor_count = 2, uint32_t nominal_rate_hz = 0);
  void stopVideo();
  // Process original tail events on the calling thread while awaiting STOP.
  // Handler must not reenter Client. Deadline/queue/decode failures require
  // closing the connection; no automatic STOP retry or capture restart.
  void stopVideo(const std::function<void(const Frame&)>& tail);
  ImuStreamStatus stopImu();
  ImuStreamStatus stopImu(const std::function<void(const Frame&)>& tail);
  void sendVideoAck(uint32_t last_frame_id);
  LidarStatus startLidar(LidarModel model);
  LidarStatus stopLidar();
  LidarStatus lidarStatus();
  // Same idle-only hardware operation and result as the Host SDK.
  LidarPowerStatus lidarPowerStatus(LidarModel model,uint32_t timeout_ms=3000) {
    return ::prism::detail::lidarPowerCommand(*this,model,0,timeout_ms);
  }
  LidarSpeedStatus lidarSpeedStatus(LidarModel model,uint32_t timeout_ms=3000) {
    return ::prism::detail::lidarSpeedCommand(*this,model,0,timeout_ms);
  }
  LidarSpeedStatus setLidarSpeedMode(LidarModel model,LidarSpeedMode mode,uint32_t timeout_ms=5000) {
    if(mode!=LidarSpeedMode::Normal && mode!=LidarSpeedMode::Low)
      throw std::invalid_argument("select Normal or Low motor speed");
    return ::prism::detail::lidarSpeedCommand(*this,model,static_cast<uint8_t>(mode),timeout_ms);
  }
  LidarPowerStatus setLidarStandby(LidarModel model,bool standby,uint32_t timeout_ms=10000) {
    return ::prism::detail::lidarPowerCommand(*this,model,standby?2:1,timeout_ms);
  }
  LidarNetworkStatus lidarNetworkStatus();
  LidarNetworkStatus saveLidarNetworkConfiguration(const LidarNetworkConfiguration& configuration);
  LidarNetworkStatus probeLidarNetwork();
  // Idle only. Searches on the device's end0 without applying any setting.
  LidarDiscovery discoverLidars();
  RoverRtcmStatus startRoverRtcm();
  RoverRtcmStatus stopRoverRtcm();
  bool streamTransferActive() const noexcept;
  NtpTimeSyncResult synchronizeTimeNtpLike(uint32_t sample_count = 12, uint32_t timeout_ms = 1000);
  SystemTimeSyncResult synchronizeSystemTime(uint32_t sample_count = 12,
      uint32_t verification_sample_count = 6, uint32_t timeout_ms = 1000);
  // Supply an explicit external UTC label; RK remains a follower of Sensor Board.
  // Captures timestamp at entry and accounts for elapsed monotonic time.
  SystemTimeSyncResult setDeviceTime(uint64_t utc_us, uint32_t timeout_ms = 25000);
  Frame command(FrameType type, const std::vector<uint8_t>& payload = {}, uint32_t timeout_ms = 3000);
  // Raw LiDAR/rover/RTK/heartbeat events; raw camera/IMU is opt-in in ClientOptions.
  // Timeout throws Error(Timeout), unlike the typed optional read methods.
  Frame readFrame(uint32_t timeout_ms = 3000);
  uint64_t droppedRawFrames() const noexcept;
  RawQueueStats rawQueueStats() const;
  SystemUpgradeResult upgradeSystem(const std::string& package_path,
      const UpgradeOptions& options = {},
      const std::function<void(const SystemUpgradeProgress&)>& progress = {});
  SensorBoardUpdateJob startSensorBoardUpdate(const std::string& image_path,
      const SensorBoardUpdateOptions& options = {});
  SensorBoardUpdateJob sensorBoardUpdateStatus(uint64_t task_id = 0);

 private:
  Frame commandDraining(FrameType stop, const std::function<void(const Frame&)>& tail);
  VideoStatus startGpuProfile(uint32_t fps, uint32_t options);
  UpgradeStatus upgradeAgentImage(const std::vector<uint8_t>& image,
      const UpgradeOptions& options, const std::function<void(const UpgradeStatus&)>& progress, bool full_package = false);
  SensorBoardUpgradeStatus upgradeSensorBoardImage(const std::vector<uint8_t>& image,
      const UpgradeOptions& options, const std::function<void(const SensorBoardUpgradeStatus&)>& progress);
  struct Impl;
  std::unique_ptr<Impl> impl_;
  Impl& connected();
};

} // namespace prism::rklocal
