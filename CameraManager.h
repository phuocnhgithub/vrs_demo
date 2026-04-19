#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>
#include <libcamera/libcamera.h>

namespace vrs_sample_apps {

class CameraDevice;
class VrsCameraStream;

/**
 * Singleton Manager to oversee all Camera Devices.
 * Ensures libcamera::CameraManager is managed correctly.
 */
class CameraManager {
 public:
  CameraManager();
  ~CameraManager();
  void addStream(const std::string& camID, std::shared_ptr<VrsCameraStream> stream);
  void setup();
  void start();
  void stop();

  CameraManager(const CameraManager&) = delete;
  CameraManager& operator=(const CameraManager&) = delete;
  CameraManager(CameraManager&&) = delete;
  CameraManager& operator=(CameraManager&&) = delete;

 private:
  std::shared_ptr<CameraDevice> getDevice(const std::string& cameraID);

  std::unique_ptr<libcamera::CameraManager> native_cm_;
  std::map<std::string, std::shared_ptr<CameraDevice>> devices_;
  std::map<std::string, std::vector<std::shared_ptr<VrsCameraStream>>> pendingStreams_;
  std::map<const libcamera::Stream*, std::shared_ptr<VrsCameraStream>> streamMap_;
};
} // namespace vrs_sample_apps