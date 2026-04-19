#include "MPU6050.h"

#include <iostream>
#include <stdexcept>
#include <cstddef>

namespace vrs_sample_apps {

MPU6050::MPU6050(const std::string& device_name) {
    ctx = iio_create_context_from_uri("local:");
    if (!ctx) {
        throw std::runtime_error("Unable to create IIO context.");
    }

    dev = iio_context_find_device(ctx, device_name.c_str());
    if (!dev) dev = iio_context_find_device(ctx, "iio:device0");
    if (!dev) {
        iio_context_destroy(ctx);
        throw std::runtime_error("Unable to find the device: " + device_name);
    }

    double target_hz = 10.0;
    iio_device_attr_write_double(dev, "sampling_frequency", target_hz);

    ax = iio_device_find_channel(dev, "accel_x", false);
    ay = iio_device_find_channel(dev, "accel_y", false);
    az = iio_device_find_channel(dev, "accel_z", false);
    if (ax) iio_channel_enable(ax);
    if (ay) iio_channel_enable(ay);
    if (az) iio_channel_enable(az);

    gx = iio_device_find_channel(dev, "anglvel_x", false);
    gy = iio_device_find_channel(dev, "anglvel_y", false);
    gz = iio_device_find_channel(dev, "anglvel_z", false);
    if (gx) iio_channel_enable(gx);
    if (gy) iio_channel_enable(gy);
    if (gz) iio_channel_enable(gz);

    buf = iio_device_create_buffer(dev, 1, false);
    if (!buf) {
        iio_context_destroy(ctx);
        throw std::runtime_error("Unable to create buffer for device.");
    }

    accel_scale = 16384;
    gyro_scale = 131;
}

MPU6050::~MPU6050() {
    if (buf) iio_buffer_destroy(buf);
    if (ctx) iio_context_destroy(ctx);
}

void MPU6050::setSampleRate(double hz) {
    iio_device_attr_write_double(dev, "sampling_frequency", hz);
}

bool MPU6050::read_data(std::array<int16_t, 3>& accel, std::array<int16_t, 3>& gyro) {
    if (iio_buffer_refill(buf) < 0) return false;

    void *start = iio_buffer_start(buf);
    void *end = iio_buffer_end(buf);
    ptrdiff_t step = iio_buffer_step(buf);

    for (uint8_t *ptr = static_cast<uint8_t*>(start); ptr < static_cast<uint8_t*>(end); ptr += step) {
        iio_channel_read(ax, buf, &accel[0], sizeof(accel[0]));
        iio_channel_read(ay, buf, &accel[1], sizeof(accel[1]));
        iio_channel_read(az, buf, &accel[2], sizeof(accel[2]));

        // Read Gyro
        iio_channel_read(gx, buf, &gyro[0], sizeof(gyro[0]));
        iio_channel_read(gy, buf, &gyro[1], sizeof(gyro[1]));
        iio_channel_read(gz, buf, &gyro[2], sizeof(gyro[2]));
/*        
        std::cout << "Accelerometer (X, Y, Z): "
              << accel[0]  << ", "
              << accel[1]  << ", "
              << accel[2]  << " - ";

        std::cout << "Gyroscope (X, Y, Z): "
              << gyro[0]  << ", "
              << gyro[1]  << ", "
              << gyro[2]  << std::endl;
*/
    }
    return true;
}
} // namespace vrs_sample_apps