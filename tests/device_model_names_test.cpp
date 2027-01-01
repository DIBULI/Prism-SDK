#include <prism/usb/exposure.hpp>
#include <cstring>
#include <stdexcept>

int main() {
  using prism::DeviceModel;
  static_assert(static_cast<unsigned>(DeviceModel::Prism413GSV0)==1);
  static_assert(static_cast<unsigned>(DeviceModel::Prism415RSV0)==2);
  static_assert(static_cast<unsigned>(DeviceModel::Prism21312V0)==3);
  static_assert(static_cast<unsigned>(DeviceModel::Prism413GSV0Mono) == 5);
  static_assert(prism::cameraMinExposureUs(DeviceModel::Prism413GSV0Mono) == 30);
  static_assert(prism::cameraMinExposureUs(DeviceModel::Prism413GSV0) == 50);
  static_assert(prism::cameraMinExposureUs(DeviceModel::Unknown) == 50);
  static_assert(DeviceModel::Prism21315V0 == DeviceModel::Prism21312V0);
  if (std::strcmp(prism::deviceModelName(DeviceModel::Prism413GSV0),"413GSV0") ||
      std::strcmp(prism::deviceModelName(DeviceModel::Prism413GSV0Mono), "413GSV0-Mono") ||
      std::strcmp(prism::deviceModelName(DeviceModel::Prism415RSV0),"415RSV0") ||
      std::strcmp(prism::deviceModelName(DeviceModel::Prism21312V0),"21312V0") ||
      std::strcmp(prism::deviceModelName(DeviceModel::Prism21315V0),"21312V0"))
    throw std::runtime_error("Product names changed wire identity or canonical output");
}
