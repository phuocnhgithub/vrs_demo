#pragma once

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <atomic>

#include <vrs/RecordFileWriter.h>
#include <vrs/StreamId.h>
#include "SharedDefinitions.h"

namespace vrs_sample_apps {

class VrsCreator {
 public:
  static std::unique_ptr<VrsCreator> create(const std::string& vrsfilename);

  VrsCreator(const VrsCreator&) = delete;
  VrsCreator& operator=(const VrsCreator&) = delete;
  VrsCreator(VrsCreator&&) = delete;
  VrsCreator& operator=(VrsCreator&&) = delete;

  void start();
  void stop();

  std::shared_ptr<vrs::Recordable> createImuStream();
  std::shared_ptr<vrs::Recordable> createCameraStream(const ImageConfig& config);

  void registerStream(std::shared_ptr<vrs::Recordable> recordable);

  vrs::RecordFileWriter& getWriter() { return writer_; }
  bool isRecording() const { return recording_; }

 private:
  explicit VrsCreator(const std::string& filename);

  std::string vrsFilename_;
  vrs::RecordFileWriter writer_;
  std::vector<std::shared_ptr<vrs::Recordable>> streams_;
  std::atomic<bool> recording_{false};
};

} // namespace vrs_sample_apps