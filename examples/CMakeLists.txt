# Examples CMakeLists.txt
cmake_minimum_required(VERSION 3.16)

# Find PQC library
find_package(PQC REQUIRED)

# RPi4 test executable
add_executable(rpi4_test rpi4_test.c)
target_link_libraries(rpi4_test pqc)
target_compile_definitions(rpi4_test PRIVATE RPI4_BUILD=1)

# ESP32-CAM test executable (for cross-compilation)
add_executable(esp32_cam_test esp32_cam_test.c)
target_link_libraries(esp32_cam_test pqc)
target_compile_definitions(esp32_cam_test PRIVATE ESP32_CAM_BUILD=1)

# Cross-platform communication demo
add_executable(cross_platform_demo cross_platform_demo.c)
target_link_libraries(cross_platform_demo pqc)

# IoT MQTT example
add_executable(iot_mqtt iot_mqtt.c)
target_link_libraries(iot_mqtt pqc)

# OTA update example
add_executable(ota_update ota_update.c)
target_link_libraries(ota_update pqc)

# Real hardware demo
add_executable(real_hardware_demo real_hardware_demo.c)
target_link_libraries(real_hardware_demo pqc)

# Platform-specific configurations
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm.*")
    # ARM-specific settings for RPi4
    target_compile_definitions(rpi4_test PRIVATE ARM_PLATFORM=1)
    target_compile_definitions(cross_platform_demo PRIVATE ARM_PLATFORM=1)
    target_compile_definitions(real_hardware_demo PRIVATE ARM_PLATFORM=1)
endif()

if(CMAKE_SYSTEM_PROCESSOR MATCHES "xtensa.*")
    # Xtensa-specific settings for ESP32-CAM
    target_compile_definitions(esp32_cam_test PRIVATE XTENSA_PLATFORM=1)
    target_compile_definitions(cross_platform_demo PRIVATE XTENSA_PLATFORM=1)
    target_compile_definitions(real_hardware_demo PRIVATE XTENSA_PLATFORM=1)
endif()

# Install examples
install(TARGETS rpi4_test esp32_cam_test cross_platform_demo iot_mqtt ota_update real_hardware_demo
        RUNTIME DESTINATION bin)