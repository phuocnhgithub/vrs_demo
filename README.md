# VRS Demo: Visual Recording System Integration

This project demonstrates a high-performance recording system that captures synchronized camera frames and IMU (Inertial Measurement Unit) data, serializing them into the **VRS (Visual Recording System)** format. It is designed to run on Linux-based systems (such as Raspberry Pi) utilizing `libcamera` for imaging and `libiio` for motion sensing.

## Features

- **Multi-Stream Recording**: Supports concurrent capture of multiple camera streams (e.g., VGA and 1080p) and IMU data. The demo is developed on a Raspberry Pi 4, which supports a single CSI port. To emulate the multi-stream recording feature of VRS, I created two parallel streams of raw frame: a low-resolution stream (640×480) and a high-resolution stream (1920×1080).
- **Custom VRS Layouts**: Implements specialized `vrs::AutoDataLayout` for camera metadata (exposure, temperature) and IMU samples (accel/gyro).

## Building the Project

The project uses CMake for its build system. Ensure your `CMAKE_MODULE_PATH` includes the location of the VRS CMake modules.

```bash
mkdir build && cd build
cmake ..
make -j$(nproc)
```

## Usage

```bash
./main_camera <recording duration>
vrsplayer demo.vrs
```

## Reference
How to build and install VRS: https://github.com/facebookresearch/vrs