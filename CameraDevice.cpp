#include "CameraDevice.h"
#include <iostream>

using namespace libcamera;

namespace vrs_sample_apps {

CameraDevice::CameraDevice(std::shared_ptr<Camera> camera) : camera_(camera) {}

CameraDevice::~CameraDevice() { stop(); }

int CameraDevice::addStream(const ImageConfig& config) {
  streamConfigs_.push_back(config);
  return streamConfigs_.size() - 1;
}

const Stream* CameraDevice::getStream(int index) const {
  if (index >= 0 && index < (int)config_->size()) {
    return config_->at(index).stream();
  }
  return nullptr;
}

bool CameraDevice::init() {
  if (camera_->acquire() < 0) return false;

  std::vector<StreamRole> roles(streamConfigs_.size(), StreamRole::Raw);
  config_ = camera_->generateConfiguration(roles);

  for (size_t i = 0; i < streamConfigs_.size(); ++i) {
    StreamConfiguration& cfg = config_->at(i);
    cfg.size.width = streamConfigs_[i].width;
    cfg.size.height = streamConfigs_[i].height;
    cfg.pixelFormat = libcamera::formats::NV12;
  }

  config_->validate();
  for (size_t i = 0; i < streamConfigs_.size(); ++i) {
        std::cout << "Validated configuration for stream " << i << " is: " << config_->at(i).toString() << std::endl;
  }
  if (camera_->configure(config_.get()) < 0) return false;

  allocator_ = std::make_unique<FrameBufferAllocator>(camera_);
  for (auto& cfg : *config_) {
    if (allocator_->allocate(cfg.stream()) < 0) return false;
  }

  for (size_t i = 0; i < config_->size(); ++i) {
    Stream* stream = config_->at(i).stream();
    const auto& buffers = allocator_->buffers(stream);
    for (size_t j = 0; j < buffers.size(); ++j) {
      if (i == 0) requests_.push_back(camera_->createRequest());
      requests_[j]->addBuffer(stream, buffers[j].get());
      mapBuffer(buffers[j].get());
    }
  }

  camera_->requestCompleted.connect(this, &CameraDevice::requestComplete);
  return true;
}

void CameraDevice::start() {
  isRunning_ = true;
  camera_->start();
  for (auto& req : requests_) camera_->queueRequest(req.get());
}

void CameraDevice::stop() {
  if (!isRunning_) return;
  isRunning_ = false;

  // Disconnect signal first to prevent requestComplete from being called 
  // while the camera is in the "Stopping" state.
  camera_->requestCompleted.disconnect(this);

  camera_->stop();

  requests_.clear();
  mappedBuffers_.clear();

  if (config_) {
    for (auto& cfg : *config_) allocator_->free(cfg.stream());
  }
  camera_->release();
}

void CameraDevice::mapBuffer(FrameBuffer* buffer) {
  auto image = Image::fromFrameBuffer(buffer, Image::MapMode::ReadOnly);
  mappedBuffers_[buffer] = std::move(image);
}

// TODO: Handle other pixelFormats
void CameraDevice::writeBuffer(const Stream* stream, FrameBuffer* buffer) {
  Image* image = mappedBuffers_[buffer].get();
  if (!image || !config_) return;

  // Find the configuration for this specific stream to get width, height, and stride
  const StreamConfiguration* cfg = nullptr;
  for (const auto& c : *config_) {
    if (c.stream() == stream) {
      cfg = &c;
      break;
    }
  }
  if (!cfg) return;

  unsigned int width = cfg->size.width;
  unsigned int height = cfg->size.height;
  unsigned int stride = cfg->stride;
  const auto& planes = buffer->metadata().planes();

  std::vector<uint8_t> aggregatedData;
  aggregatedData.reserve(width * height * 3 / 2); // Standard size for YUV 4:2:0

  // Plane 0: Y (Luminance)
  // We copy row-by-row to strip out any stride/padding
  libcamera::Span<uint8_t> yData = image->data(0);
  for (unsigned int y = 0; y < height; ++y) {
    aggregatedData.insert(aggregatedData.end(), 
                          yData.begin() + (y * stride), 
                          yData.begin() + (y * stride) + width);
  }

  if (planes.size() == 3) {
    // Case 1: libcamera gives 3 planes (Y, U, V). We must interleave U and V for NV12.
    libcamera::Span<uint8_t> uData = image->data(1);
    libcamera::Span<uint8_t> vData = image->data(2);
    unsigned int chromaStride = stride / 2;
    unsigned int chromaWidth = width / 2;
    unsigned int chromaHeight = height / 2;

    for (unsigned int y = 0; y < chromaHeight; ++y) {
      for (unsigned int x = 0; x < chromaWidth; ++x) {
        aggregatedData.push_back(uData[y * chromaStride + x]);
        aggregatedData.push_back(vData[y * chromaStride + x]);
      }
    }
  } else if (planes.size() == 2) {
    // Case 2: libcamera already gives 2 planes (Y, UV-interleaved).
    // We still copy row-by-row to strip stride from the UV plane.
    libcamera::Span<uint8_t> uvData = image->data(1);
    unsigned int uvHeight = height / 2;
    for (unsigned int y = 0; y < uvHeight; ++y) {
      aggregatedData.insert(aggregatedData.end(), 
                            uvData.begin() + (y * stride), 
                            uvData.begin() + (y * stride) + width);
    }
  }

  if (callback_) {
    callback_(stream, buffer->metadata().sequence, aggregatedData.data(), aggregatedData.size());
  }
}

void CameraDevice::requestComplete(Request* request) {
  if (request->status() == Request::RequestCancelled) return;

  for (auto& [stream, buffer] : request->buffers()) 
    writeBuffer(stream, buffer);

  if (!isRunning_) return;

  request->reuse(Request::ReuseBuffers);
  camera_->queueRequest(request);
}
} // namespace vrs_sample_apps