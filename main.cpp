#include <cstdlib>
#include <iostream>
#include <thread>
#include <csignal>
#include <atomic>
#include <chrono>

#include "VrsCreator.h"
#include "VrsCameraStream.h"
#include "CameraDevice.h"
#include "CameraManager.h"
#include "VrsIMUStream.h"
#include "MPU6050.h"

using namespace vrs_sample_apps;

static std::atomic<bool> g_keepRunning{true};

void signalHandler(int signum) {
  std::cout << "\nInterrupt signal (" << signum << ") received. Stopping recording..." << std::endl;
  g_keepRunning = false;
}

int main(int argc, char* argv[]) {
  int recording_duration_sec = 1; // Default recording duration is 1 second

  if (argc > 1) {
    try {
      recording_duration_sec = std::stoi(argv[1]);
    } catch (const std::exception& e) {
      std::cerr << "Invalid duration argument. Using default of " << recording_duration_sec << " seconds." << std::endl;
    }
  }

  std::signal(SIGINT, signalHandler);

  auto creator = VrsCreator::create("demo.vrs");

  std::unordered_map<std::string, std::vector<ImageConfig>> imageConfigs = {
    {"cam0", {{640, 480, 0, vrs::PixelFormat::YUV_420_NV12},
              {1920, 1080, 0, vrs::PixelFormat::YUV_420_NV12},}
    },
  };

  CameraManager cm;
  for (auto& [camID, configs] : imageConfigs) {
    for (auto& config : configs) {
      auto vrsCameraStream = creator->createCameraStream(config);
      creator->registerStream(vrsCameraStream);
      cm.addStream(camID, std::static_pointer_cast<VrsCameraStream>(vrsCameraStream));
    }
  }
  cm.setup();

  auto imuStreamRec = creator->createImuStream();
  auto imuStream = std::static_pointer_cast<VrsIMUStream>(imuStreamRec);
  creator->registerStream(imuStreamRec);
  
  cm.start();
  imuStream->start(std::make_unique<MPU6050>("mpu6050"));
  creator->start();

  auto startTime = std::chrono::steady_clock::now();
  while (g_keepRunning) {
    if (std::chrono::steady_clock::now() - startTime >= std::chrono::seconds(recording_duration_sec)) {
      break;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  creator->stop();
  imuStream->stop();
  
  return 0;
}
