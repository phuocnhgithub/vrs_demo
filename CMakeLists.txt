cmake_minimum_required(VERSION 3.31)
project(main_camera)

# --- Dependencies ---
list(APPEND CMAKE_MODULE_PATH "/usr/local/lib/cmake/vrslib/cmake")

# Core VRS and Ocean
find_package(Ocean REQUIRED)
add_library(Ocean::ocean ALIAS ocean)
find_package(vrslib REQUIRED)

# Hardware Libraries (libcamera and libiio)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CAMERA REQUIRED libcamera)
pkg_check_modules(IIO REQUIRED libiio)

# --- Executable Setup ---
set(SOURCE_FILES
    main.cpp
    VrsCreator.cpp
    CameraDevice.cpp
    CameraManager.cpp
    VrsCameraStream.cpp
    VrsIMUStream.cpp
    MPU6050.cpp
    image.cpp
)

add_executable(vrs_demo ${SOURCE_FILES})
target_compile_options(vrs_demo PRIVATE -O3)

# --- Scoped Include Directories ---
target_include_directories(vrs_demo PRIVATE
    .
    ${CAMERA_INCLUDE_DIRS}
    ${IIO_INCLUDE_DIRS}
)

# --- Link Libraries ---
target_link_libraries(vrs_demo
  PRIVATE
    ${CAMERA_LIBRARIES}
    ${IIO_LIBRARIES}
    vrs::vrslib
    vrs::vrs_logging
    vrs::vrs_os
    Ocean::ocean
)