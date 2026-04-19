#pragma once

#include <vrs/Recordable.h>

#include "SharedDefinitions.h"

namespace vrs_sample_apps {

class VrsCameraStream : public vrs::Recordable {
  static constexpr uint32_t kConfigurationRecordFormatVersion = 1;
  static const uint32_t kDataRecordFormatVersion = 1;

 public:
  explicit VrsCameraStream(const ImageConfig& config);

  VrsCameraStream(const VrsCameraStream&) = delete;
  VrsCameraStream& operator=(const VrsCameraStream&) = delete;
  VrsCameraStream(VrsCameraStream&&) = delete;
  VrsCameraStream& operator=(VrsCameraStream&&) = delete;

  const vrs::Record* createConfigurationRecord() override;
  const vrs::Record* createStateRecord() override;

  void createDataRecord(uint64_t frameCount, const uint8_t* data, int size);

  const ImageConfig& getConfig() const { return imageConfig_; }

 private:
  CameraStreamConfig config_;
  CameraStreamData data_;
  ImageConfig imageConfig_;
};
} // namespace vrs_sample_apps