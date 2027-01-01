#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace prism {

constexpr uint16_t kDefaultVid = 0x2207;
constexpr uint16_t kDefaultPid = 0x1201;
constexpr uint8_t kProtocolVersion = 1;
constexpr uint32_t kDefaultKeepaliveIntervalMs = 1000;

enum class AgentUpdateResult : uint16_t {
  None = 0,
  Pending = 1,
  Success = 2,
  Rollback = 3,
  Failed = 4,
};

enum class FrameType : uint8_t {
  Hello = 0x01,
  Time = 0x02,
  Ping = 0x03,
  DeviceInfo = 0x04,
  VideoStart = 0x06,
  VideoStop = 0x07,
  ImuStart = 0x08,
  ImuStop = 0x09,
  StreamAck = 0x0a,
  NetworkInfo = 0x0b,
  Keepalive = 0x0c,
  TimeSync = 0x0d,
  TimeSet = 0x0e,
  WifiHotspotGet = 0x0f,
  WifiHotspotSet = 0x10,
  LidarStart = 0x11,
  LidarStop = 0x12,
  LidarStatus = 0x13,
  LidarNetworkGet = 0x14,
  LidarNetworkSet = 0x15,
  LidarNetworkProbe = 0x16,
  RtkCorrectionBegin = 0x17,
  RtkCorrectionData = 0x18,
  RtkCorrectionEnd = 0x19,
  RtkCorrectionStatus = 0x1a,
  UpgradeBegin = 0x20,
  UpgradeChunk = 0x21,
  UpgradeCommit = 0x22,
  UpgradeAbort = 0x23,
  SensorBoardUpgradeBegin = 0x24,
  SensorBoardUpgradeChunk = 0x25,
  SensorBoardUpgradeCommit = 0x26,
  SensorBoardUpgradeAbort = 0x27,
  ConfigGet = 0x32,
  ConfigSet = 0x33,
  ExposureGet = 0x34,
  ExposureSet = 0x35,
  ExposureLimitsGet = 0x36,
  ExposureLimitsSet = 0x37,
  CameraControlGet = 0x4f,
  CameraControlSet = 0x50,
  CameraControlResponse = 0xc4,
  CameraControlIdleGet = 0x51,
  CameraControlIdleStage = 0x52,
  CameraControlIdleResponse = 0xc5,
  ExposureGroupGet = 0x53,
  ExposureGroupSet = 0x54,
  ExposureGroupResponse = 0xc6,
  TimeSyncPortGet = 0x38,
  TimeSyncPortSet = 0x39,
  TimeSyncRtkGet = 0x40,
  TimeSyncCorsGet = 0x41,
  TimeSyncCorsSet = 0x42,
  TimeSyncRtkSet = 0x43,
  TimeSyncRtkVersionsGet = 0x45,
  DatasetList = 0x46,
  DatasetFiles = 0x47,
  DatasetRead = 0x48,
  DeviceLogs = 0x56,
  LidarDiscover = 0x58,
  DeviceLogsResponse = 0xc8,
  LidarDiscoverResponse = 0xca,
  LidarPowerGet = 0x49,
  LidarPowerSet = 0x4a,
  LidarPowerResponse = 0xc0,
  LidarSpeedGet = 0x4c,
  LidarSpeedSet = 0x4d,
  LidarSpeedResponse = 0xc2,
  SensorMaintenance = 0x4b,
  SensorMaintenanceResponse = 0xc1,
  DatasetListResponse = 0xbd,
  DatasetFilesResponse = 0xbe,
  DatasetReadResponse = 0xbf,
  GnssTimingStatus = 0x3a,
  RoverRtcmStart = 0x3b,
  RoverRtcmStop = 0x3c,
  GnssReceptionStatus = 0x3d,
  HelloResponse = 0x81,
  TimeResponse = 0x82,
  Pong = 0x83,
  Heartbeat = 0x84,
  DeviceInfoResponse = 0x85,
  VideoStatus = 0x88,
  ImuSample = 0x89,
  ImuStatus = 0x8a,
  VideoChunk = 0x8b,
  VideoMeta = 0x8c,
  NetworkInfoResponse = 0x8d,
  TimeSyncResponse = 0x8e,
  TimeSetResponse = 0x8f,
  WifiHotspotStatus = 0x90,
  LidarStatusResponse = 0x91,
  LidarPoints = 0x92,
  LidarNetworkStatus = 0x93,
  LidarImuSample = 0x94,
  RtkCorrectionStatusResponse = 0x95,
  RoverRtcm = 0x98,
  UpgradeStatus = 0xa0,
  SensorBoardUpgradeStatus = 0xa1,
  ConfigResponse = 0xb2,
  ExposureResponse = 0xb3,
  ExposureLimitsResponse = 0xb4,
  TimeSyncPortStatus = 0xb5,
  TimeSyncRtkStatus = 0xb9,
  TimeSyncCorsStatus = 0xba,
  TimeSyncRtkVersions = 0xbc,
  GnssTimingStatusResponse = 0xb6,
  RoverRtcmStatus = 0xb7,
  GnssReceptionStatusResponse = 0xb8,
  Error = 0xff,
};

enum class LidarModel : uint8_t {
  None = 0,
  Mid360 = 1,
  Mid360S = 2,
  Xt32 = 3,  // Hesai PandarXT-32 (not XT32M2X).
  Mid360L = 4,
};

constexpr bool isLivoxModel(LidarModel model) {
  return model == LidarModel::Mid360 || model == LidarModel::Mid360S ||
         model == LidarModel::Mid360L;
}

enum class UsbLinkSpeed : uint8_t {
  Unknown = 0,
  UsbLowSpeed = 1,
  UsbFullSpeed = 2,
  UsbHighSpeed = 3,
  UsbSuperSpeed = 4,
  UsbSuperSpeedPlus = 5,
};

enum class SensorBoardTimeSyncSource : uint8_t {
  Internal = 0,
  Unsynced = Internal,
  RkPtp = 1,
  Gps = 2,
};

enum class ImuInitErrorReason : uint8_t {
  None = 0,
  WhoAmIMismatch = 1,
  ConfigurationReadbackMismatch = 2,
  FifoBusInvalid = 3,
  SampleTimeout = 4,
  Unknown = 5,
};

enum class SensorBoardErrorCode : uint8_t {
  None = 0,
  CameraInitialization = 1,
  TcInitialization = 2,
  CameraRuntime = 3,
  DdrFifoOverflow = 4,
  DdrAxi = 5,
  TcUnderflow = 6,
  TcClockLost = 7,
  CameraStreamStalled = 8,
  CameraNotReady = 9,
  ControlLinkOffline = 10,
  Multiple = 11,
};

enum SensorBoardErrorFlag : uint32_t {
  SensorBoardCameraInitMask = 0x0000000fu,
  SensorBoardTcInit = 0x00000010u,
  SensorBoardCameraRuntimeMask = 0x00000f00u,
  SensorBoardDdrFifoOverflow = 0x00001000u,
  SensorBoardDdrAxi = 0x00002000u,
  SensorBoardTcUnderflow = 0x00004000u,
  SensorBoardTcClockLost = 0x00008000u,
  SensorBoardCameraStreamStalled = 0x01000000u,
  SensorBoardCameraNotReady = 0x02000000u,
  SensorBoardControlLinkOffline = 0x04000000u,
  SensorBoardKnownErrorMask = 0x0700ff1fu,
};

struct DeviceWifiInfo {
  bool present = false;
  bool enabled = false;
  bool access_point_running = false;
  bool dhcp_running = false;
  bool persisted = false;
  int32_t error_code = 0;
  std::string interface_name;
  std::string ssid;
  std::string address;
  std::string error;
};

enum class DeviceModel : uint8_t {
  Unknown = 0,
  Prism413GSV0 = 1,
  Prism415RSV0 = 2,
  Prism21312V0 = 3,
  // Wire value 4 is reserved for ReCons.
  Prism413GSV0Mono = 5,
  Prism21315V0 = Prism21312V0,  // Source compatibility; same wire model ID.
};

inline const char* deviceModelName(DeviceModel model) {
  switch (model) {
    case DeviceModel::Prism413GSV0: return "413GSV0";
    case DeviceModel::Prism413GSV0Mono: return "413GSV0-Mono";
    case DeviceModel::Prism415RSV0: return "415RSV0";
    case DeviceModel::Prism21312V0: return "21312V0";
    default: return "Unknown";
  }
}

struct DeviceInfo {
  std::wstring path;
  std::wstring serial_number;
  uint16_t vendor_id = kDefaultVid;
  uint16_t product_id = kDefaultPid;

  // Status fields are filled by Client::deviceInfo(). Enumeration leaves
  // them at their default values.
  uint16_t info_version = 0;
  UsbLinkSpeed usb_speed = UsbLinkSpeed::Unknown;
  bool usb3_connected = false;
  bool sensor_board_online = false;
  bool sensor_board_time_synced = false;
  SensorBoardTimeSyncSource sensor_board_time_sync_source =
      SensorBoardTimeSyncSource::Internal;
  uint8_t detected_imu_count = 0;
  uint8_t detected_camera_count = 0;
  uint8_t imu_present_mask = 0;
  uint8_t imu_receiving_mask = 0;
  uint8_t imu_time_synced_mask = 0;
  uint8_t imu_init_error_mask = 0;
  std::array<ImuInitErrorReason, 2> imu_init_error_reason{
      ImuInitErrorReason::None, ImuInitErrorReason::None};
  uint8_t camera_present_mask = 0;
  uint8_t camera_streaming_mask = 0;
  SensorBoardErrorCode sensor_board_error_code =
      SensorBoardErrorCode::None;
  uint32_t sensor_board_error_flags = 0;
  std::string sensor_board_error;
  uint16_t imu_fps = 0;
  uint16_t camera_fps = 0;
  std::string product_serial;
  DeviceWifiInfo wifi;
  // Agent's verified, cached identity; enumeration/legacy v4 leaves Unknown.
  // Independent of USB PID/name and current per-camera health masks.
  DeviceModel device_model = DeviceModel::Unknown;
};

struct Frame {
  FrameType type = FrameType::Error;
  uint16_t flags = 0;
  uint32_t sequence = 0;
  std::vector<uint8_t> payload;
};

struct HelloInfo {
  uint16_t protocol_version = 0;
  uint16_t header_size = 0;
  uint32_t max_payload = 0;
  std::string app;
  std::string version;
  uint32_t process_id = 0;
  uint64_t process_started_monotonic_us = 0;
  AgentUpdateResult update_result = AgentUpdateResult::None;
  std::string update_version;
  std::string sensor_board_version;
};

// The Agent must report the exact version embedded in this Host SDK library.
std::string hostSdkVersion();

struct DeviceVersions {
  std::string agent;
  std::string sensor_board;
  std::string combined;
};

std::string frameTypeName(FrameType type);

}  // namespace prism
