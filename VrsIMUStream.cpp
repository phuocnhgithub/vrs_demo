#include "VrsIMUStream.h"
#include "VrsCameraStream.h"

#include <vrs/Compressor.h>

namespace vrs_sample_apps {

VrsIMUStream::VrsIMUStream()
    : Recordable(vrs::RecordableTypeId::MotionRecordableClass, kMotionStreamFlavor) {
  setCompression(vrs::CompressionPreset::ZstdMedium);
  addRecordFormat(
      vrs::Record::Type::CONFIGURATION,
      kConfigurationRecordFormatVersion,
      config_.getContentBlock(),
      {&config_});
  addRecordFormat(
      vrs::Record::Type::DATA,
      kDataRecordFormatVersion,
      data_.getContentBlock(),
      {&data_});
}

const vrs::Record* VrsIMUStream::createConfigurationRecord() {
  config_.motionStreamParam.set(kMotionValue);
  return createRecord(
      getTimestampSec(),
      vrs::Record::Type::CONFIGURATION,
      kConfigurationRecordFormatVersion,
      vrs::DataSource(config_));
}

const vrs::Record* VrsIMUStream::createStateRecord() {
  return createRecord(getTimestampSec(), vrs::Record::Type::STATE, 0);
}

void VrsIMUStream::start(std::unique_ptr<IMUSensor> sensor) {
  sensor_ = std::move(sensor);
  running_.store(true);
  worker_ = std::thread(&VrsIMUStream::threadLoop, this);
}

void VrsIMUStream::stop() {
  running_.store(false);
  if (worker_.joinable()) {
    worker_.join();
  }
}

void VrsIMUStream::threadLoop() {
  std::array<int16_t, 3> accel, gyro;
  while (running_) {
    if (sensor_->read_data(accel, gyro)) {
      data_.accel.set(accel.data(), 3);
      data_.gyro.set(gyro.data(), 3);
      createRecord(
          getTimestampSec(), vrs::Record::Type::DATA, kDataRecordFormatVersion, vrs::DataSource(data_));
    }
    // Throttle slightly to prevent 100% CPU if sensor is non-blocking
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
}

} // namespace vrs_sample_apps