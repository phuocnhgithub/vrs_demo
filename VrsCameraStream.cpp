#include "VrsCameraStream.h"

#include <chrono>
#include <iostream>

#include <vrs/Compressor.h>

namespace vrs_sample_apps {

double now() {
  using namespace std::chrono;
  return duration_cast<duration<double>>(steady_clock::now().time_since_epoch()).count();
}

double getTimestampSec() {
  static double kStartTime = now();
  return (now() - kStartTime);
}

VrsCameraStream::VrsCameraStream(const ImageConfig& config)
    : Recordable(RecordableTypeId::ForwardCameraRecordableClass, kCameraStreamFlavor), imageConfig_(config) {
  setCompression(vrs::CompressionPreset::ZstdMedium);
  addRecordFormat(
      Record::Type::CONFIGURATION,
      kConfigurationRecordFormatVersion,
      config_.getContentBlock(),
      {&config_});

  addRecordFormat(
      Record::Type::DATA,
      kDataRecordFormatVersion,
      data_.getContentBlock() + ContentBlock(ImageFormat::RAW),
      {&data_});
}

const Record* VrsCameraStream::createConfigurationRecord() {
  config_.width.set(imageConfig_.width);
  config_.height.set(imageConfig_.height);
  config_.pixelFormat.set(imageConfig_.pixelFormat);
  config_.cameraCalibration.stage(CALIBRATION_VALUES);

  return createRecord(
      getTimestampSec(),
      Record::Type::CONFIGURATION,
      kConfigurationRecordFormatVersion,
      DataSource(config_));
}

const Record* VrsCameraStream::createStateRecord() {
  return createRecord(getTimestampSec(), Record::Type::STATE, 0);
}

// TODO: stop using default metadata, use libcamera to get & record camera metadata
void VrsCameraStream::createDataRecord(uint64_t frameCount, const uint8_t* data, int size) {
  data_.exposureTime.set(47390873);
  data_.exposure.set(2.5f);
  data_.frameCounter.set(frameCount);
  data_.cameraTemperature.set(38.5f);

  createRecord(
      getTimestampSec(),
      Record::Type::DATA,
      kDataRecordFormatVersion,
      DataSource(data_, {data, static_cast<size_t>(size)}));
}

} // namespace vrs_sample_apps