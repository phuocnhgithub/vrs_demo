#pragma once

#include <array>
#include <atomic>
#include <thread>
#include <memory>
#include <vrs/Recordable.h>
#include "SharedDefinitions.h"

namespace vrs_sample_apps {

class IMUSensor {
 public:
  virtual ~IMUSensor() = default;
  virtual bool read_data(std::array<int16_t, 3>& accel, std::array<int16_t, 3>& gyro) = 0;
  virtual void setSampleRate(double hz) = 0;
};

class VrsIMUStream : public vrs::Recordable {
  static const uint32_t kConfigurationRecordFormatVersion = 1;
  static const uint32_t kDataRecordFormatVersion = 1;

 public:
  VrsIMUStream();

  const vrs::Record* createConfigurationRecord() override;
  const vrs::Record* createStateRecord() override;

  void start(std::unique_ptr<IMUSensor> sensor);
  void stop();

 private:
  void threadLoop();

  MotionStreamConfig config_;
  IMULayout data_;
  std::unique_ptr<IMUSensor> sensor_;
  std::atomic<bool> running_{false};
  std::thread worker_;
};

} // namespace vrs_sample_apps