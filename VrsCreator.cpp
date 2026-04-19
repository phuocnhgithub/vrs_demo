#include "VrsCreator.h"
#include "VrsCameraStream.h"
#include "VrsIMUStream.h"
#define DEFAULT_LOG_CHANNEL "vrs_demo" 
#include <vrs/TagConventions.h>
#include <vrs/oss/logging/Verify.h>

namespace vrs_sample_apps {

VrsCreator::VrsCreator(const std::string& filename) : vrsFilename_(filename) {}

std::unique_ptr<VrsCreator> VrsCreator::create(const std::string& vrsfilename) {
  return std::unique_ptr<VrsCreator>(new VrsCreator(vrsfilename));
}

void VrsCreator::start() {
  vrs::tag_conventions::addCaptureTime(writer_);
  vrs::tag_conventions::addOsFingerprint(writer_);
  writer_.setTag("purpose", "refactored_demo");

  XR_VERIFY(writer_.createFileAsync(vrsFilename_) == 0);
  writer_.autoWriteRecordsAsync([]() { return getTimestampSec() - 1; }, 1);
  recording_ = true;
}

void VrsCreator::stop() {
  recording_ = false;
  XR_VERIFY(writer_.waitForFileClosed() == 0);
}

std::shared_ptr<vrs::Recordable> VrsCreator::createImuStream() {
  return std::make_unique<VrsIMUStream>();
}

std::shared_ptr<vrs::Recordable> VrsCreator::createCameraStream(const ImageConfig& config) {
  return std::make_unique<VrsCameraStream>(config);
}

void VrsCreator::registerStream(std::shared_ptr<vrs::Recordable> recordable) {
  writer_.addRecordable(recordable.get());
  streams_.push_back(std::move(recordable));
}

} // namespace vrs_sample_apps