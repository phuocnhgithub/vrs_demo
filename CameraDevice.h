#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <atomic>
#include <vector>
#include <libcamera/libcamera.h>
#include "SharedDefinitions.h"

#include "image.h"

namespace vrs_sample_apps {

class CameraDevice {
 public:
  using FrameCallback = std::function<void(const libcamera::Stream* stream, uint64_t sequence, const uint8_t* data, size_t size)>;

  explicit CameraDevice(std::shared_ptr<libcamera::Camera> camera);
  ~CameraDevice();

  CameraDevice(const CameraDevice&) = delete;
  CameraDevice& operator=(const CameraDevice&) = delete;
  CameraDevice(CameraDevice&&) = delete;
  CameraDevice& operator=(CameraDevice&&) = delete;

  // Configuration Phase
  int addStream(const ImageConfig& config);
  const libcamera::Stream* getStream(int index) const;
  void setCallback(FrameCallback cb) { callback_ = std::move(cb); }

  // Operational Phase
  bool init();
  void start();
  void stop();

 private:
  void mapBuffer(libcamera::FrameBuffer* buffer);
  void writeBuffer(const libcamera::Stream* stream, libcamera::FrameBuffer* buffer);
  void requestComplete(libcamera::Request* request);

  std::shared_ptr<libcamera::Camera> camera_;
  std::unique_ptr<libcamera::CameraConfiguration> config_;
  std::unique_ptr<libcamera::FrameBufferAllocator> allocator_;
  std::atomic<bool> isRunning_{false};

  std::vector<ImageConfig> streamConfigs_;

  std::vector<std::unique_ptr<libcamera::Request>> requests_;
  std::map<libcamera::FrameBuffer*, std::unique_ptr<Image>> mappedBuffers_;
  FrameCallback callback_;
};
} // namespace vrs_sample_apps