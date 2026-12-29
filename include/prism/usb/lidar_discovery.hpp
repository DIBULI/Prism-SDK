#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace prism {
struct DiscoveredLidar {
  std::string ip;
  std::string serial;
  std::string model;
  uint8_t device_type;
  bool confirmed;  // false for a valid status broadcast without a Search reply
};
struct LidarDiscovery {
  std::vector<DiscoveredLidar> devices;
  bool truncated = false;
  bool broadcast_available = true;
};

// Optional extension keeps the existing RuntimeApi table ABI unchanged.
class Client;
inline constexpr char kLidarDiscoveryEntryPoint[] = "prism_usb_sdk_get_lidar_discovery_api";
struct LidarDiscoveryRuntimeApi {
  uint32_t abi_version, struct_size;
  LidarDiscovery (*discover)(Client*);
};
using GetLidarDiscoveryApi = const LidarDiscoveryRuntimeApi* (*)(uint32_t);
}  // namespace prism
