#pragma once

#include <array>
#include <cstdint>

#include "prism/usb/common.hpp"

namespace prism {

constexpr uint16_t kExposureProtocolVersion = 3;
constexpr uint16_t kExposurePayloadSize = 44;
constexpr uint16_t kExposureLimitsProtocolVersion = 2;
constexpr uint16_t kExposureLimitsPayloadSize = 28;

// Mixed21312 descriptor5 only. Group0 is cam0/3; group1 is cam1/2.
// The two entries are ordered by camera ID. Updates replace exactly one bank.
struct ExposureGroupConfiguration {
  uint8_t group = 0, automatic_camera_mask = 9, target_brightness = 35;
  bool unified_automatic = false;
  uint32_t min_exposure_us = 50, max_exposure_us = 995000;
  uint32_t effective_max_exposure_us = 0;
  uint32_t min_gain_x1024 = 1024, max_gain_x1024 = 126976;
  std::array<uint32_t, 2> manual_exposure_us{200,200};
  std::array<uint32_t, 2> gain_x1024{1024,1024};
};
std::vector<uint8_t> makeExposureGroupGetPayload(uint8_t group);
std::vector<uint8_t> makeExposureGroupSetPayload(const ExposureGroupConfiguration&);
ExposureGroupConfiguration parseExposureGroupConfiguration(const Frame&);

constexpr uint32_t kExposureFieldTargetBrightness = 1u << 0;
constexpr uint32_t kExposureFieldCamera0 = 1u << 1;
constexpr uint32_t kExposureFieldCamera1 = 1u << 2;
constexpr uint32_t kExposureFieldCamera2 = 1u << 3;
constexpr uint32_t kExposureFieldCamera3 = 1u << 4;
constexpr uint32_t kExposureFieldUnifiedAutomatic = 1u << 5;
constexpr uint32_t kExposureFieldCameraAll =
    kExposureFieldCamera0 | kExposureFieldCamera1 |
    kExposureFieldCamera2 | kExposureFieldCamera3;
constexpr uint32_t kExposureFieldAll =
    kExposureFieldTargetBrightness | kExposureFieldCameraAll |
    kExposureFieldUnifiedAutomatic;

constexpr uint32_t kExposureLimitsFieldMinExposure = 1u << 0;
constexpr uint32_t kExposureLimitsFieldMaxExposure = 1u << 1;
constexpr uint32_t kExposureLimitsFieldMinGain = 1u << 2;
constexpr uint32_t kExposureLimitsFieldMaxGain = 1u << 3;
constexpr uint32_t kExposureLimitsFieldAll =
    kExposureLimitsFieldMinExposure | kExposureLimitsFieldMaxExposure |
    kExposureLimitsFieldMinGain | kExposureLimitsFieldMaxGain;

constexpr uint8_t kCameraAutomaticMaskAll = 0x0f;
constexpr uint8_t kAutoExposureMinTargetBrightness = 1;
constexpr uint8_t kAutoExposureMaxTargetBrightness = 255;
constexpr uint8_t kAutoExposureDefaultTargetBrightness = 35;
constexpr uint32_t kCameraMinExposureUs = 50;
constexpr uint32_t kMonoCameraMinExposureUs = 30;
constexpr uint32_t cameraMinExposureUs(DeviceModel model) {
  return model == DeviceModel::Prism413GSV0Mono
      ? kMonoCameraMinExposureUs : kCameraMinExposureUs;
}
constexpr uint32_t kCameraMaxExposureUs = 995000;
constexpr uint32_t kCameraExposureHeadroomUs = 5000;
constexpr uint32_t kCameraDefaultExposureUs = 200;
constexpr uint32_t kCameraMinGainX1024 = 1024;
constexpr uint32_t kCameraMaxGainX1024 = 126976;
constexpr uint32_t kCameraGainStepX1024 = 32;
constexpr uint32_t kCameraDefaultGainX1024 = 1024;

constexpr uint32_t cameraMaxExposureUs(uint32_t camera_fps) {
  return (camera_fps >= 1u && camera_fps <= 30u) || camera_fps == 36u
             ? 1000000u / camera_fps - kCameraExposureHeadroomUs
             : 0u;
}

enum class CameraExposureMode : uint8_t {
  Automatic = 0,
  Manual = 1,
};

struct CameraExposureConfiguration {
  CameraExposureMode mode = CameraExposureMode::Automatic;
  uint32_t exposure_time_us = kCameraDefaultExposureUs;
  uint32_t gain_x1024 = kCameraDefaultGainX1024;
};

// Runtime-only state. It is intentionally not part of DeviceConfiguration and
// is never persisted by the agent.
struct ExposureConfiguration {
  uint8_t automatic_camera_mask = kCameraAutomaticMaskAll;
  uint8_t target_brightness = kAutoExposureDefaultTargetBrightness;
  // All four must be automatic. Brightest-camera / RAW highlight protection;
  // gains remain independent. Requires Sensor Board EX4 support.
  bool unified_automatic = false;
  std::array<uint32_t, 4> manual_exposure_time_us{
      kCameraDefaultExposureUs, kCameraDefaultExposureUs,
      kCameraDefaultExposureUs, kCameraDefaultExposureUs};
  std::array<uint32_t, 4> gain_x1024{
      kCameraDefaultGainX1024, kCameraDefaultGainX1024,
      kCameraDefaultGainX1024, kCameraDefaultGainX1024};
};

// Runtime-only automatic-exposure limits shared by all cameras. The Agent
// clamps max_exposure_time_us to the active FPS headroom before sending it to
// the sensor board and reports that value separately as effective_max.
struct ExposureLimits {
  uint32_t min_exposure_time_us = kCameraMinExposureUs;
  uint32_t max_exposure_time_us = kCameraMaxExposureUs;
  uint32_t effective_max_exposure_time_us =
      cameraMaxExposureUs(30u);
  uint32_t min_gain_x1024 = kCameraMinGainX1024;
  uint32_t max_gain_x1024 = kCameraMaxGainX1024;
};

// Strictly parses the current fixed-size runtime exposure response.
ExposureConfiguration parseExposureConfiguration(const Frame& frame);
ExposureLimits parseExposureLimits(const Frame& frame);
// Use a verified DeviceInfo model to interpret sub-50 us Mono responses.
ExposureConfiguration parseExposureConfiguration(const Frame& frame, DeviceModel model);
ExposureLimits parseExposureLimits(const Frame& frame, DeviceModel model);

}  // namespace prism
