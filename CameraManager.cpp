#include "CameraManager.h"
#include "CameraDevice.h"
#include "VrsCameraStream.h"

namespace vrs_sample_apps {

CameraManager::CameraManager() {
  native_cm_ = std::make_unique<libcamera::CameraManager>();
  native_cm_->start();
}

CameraManager::~CameraManager() {
  stop();
}

std::shared_ptr<CameraDevice> CameraManager::getDevice(const std::string& cameraID) {
  auto camera = native_cm_->get(cameraID);
  // Fallback to first camera if the specific ID is not found
  if (!camera && !native_cm_->cameras().empty()) {
    camera = native_cm_->cameras()[0];
  }

  if (!camera) {
    return nullptr;
  }

  // Use the actual libcamera ID to avoid duplicate CameraDevice instances
  // for the same physical hardware.
  std::string actualID = camera->id();
  if (devices_.find(actualID) == devices_.end()) {
    devices_[actualID] = std::make_shared<CameraDevice>(camera);
  }
  return devices_[actualID];
}

void CameraManager::addStream(const std::string& camID, std::shared_ptr<VrsCameraStream> stream) {
  pendingStreams_[camID].push_back(stream);
}

void CameraManager::setup() {
  for (auto& [camID, streams] : pendingStreams_) {
    auto device = getDevice(camID);
    if (!device) {
      continue;
    }
    
    std::vector<int> indices;
    for (const auto& s : streams) {
      indices.push_back(device->addStream(s->getConfig()));
    }

    if (device->init()) {
      for (size_t i = 0; i < streams.size(); ++i) {
        const libcamera::Stream* libStream = device->getStream(indices[i]);
        if (libStream) {
          streamMap_[libStream] = streams[i];
        }
      }

      device->setCallback([this](const libcamera::Stream* libStream, uint64_t seq, const uint8_t* data, size_t size) {
        auto it = streamMap_.find(libStream);
        if (it != streamMap_.end()) {
          it->second->createDataRecord(seq, data, size);
        }
      });
    }
  }
}

void CameraManager::start() {
  for (auto& [id, device] : devices_) {
    device->start();
  }
}

void CameraManager::stop() {
  for (auto& [id, device] : devices_) {
    device->stop();
  }
  
  // CRITICAL: Explicitly clear mappings to trigger destructors and release 
  // libcamera resources while native_cm_ is still active.
  streamMap_.clear();
  devices_.clear();
  pendingStreams_.clear();

  native_cm_->stop();
}

} // namespace vrs_sample_apps