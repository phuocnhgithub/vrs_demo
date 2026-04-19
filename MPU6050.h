#pragma once

#include <array>
#include <string>
#include <iio.h>

#include "VrsIMUStream.h"

namespace vrs_sample_apps {

class MPU6050 : public IMUSensor {
public:
    explicit MPU6050(const std::string& device_name = "mpu6050");
    ~MPU6050();

    bool read_data(std::array<int16_t, 3>& accel, std::array<int16_t, 3>& gyro) override;
    void setSampleRate(double hz) override;

private:
    struct iio_context *ctx;
    struct iio_device *dev;
    struct iio_buffer *buf;
    struct iio_channel *ax, *ay, *az, *gx, *gy, *gz;

    int accel_scale;
    int gyro_scale;
};

} // namespace vrs_sample_apps