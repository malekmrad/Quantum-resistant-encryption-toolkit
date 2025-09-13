cmake_minimum_required(VERSION 3.10)
project(quantum-resistant-encryption-toolkit VERSION 1.0.0 LANGUAGES C)

# Set C standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler-specific options
if(MSVC)
    add_compile_options(/W4)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O2)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g -DDEBUG)
    endif()
endif()

# Platform-specific options
if(WIN32)
    add_compile_definitions(WIN32_LEAN_AND_MEAN)
    add_compile_definitions(NOMINMAX)
endif()

# Include directories
include_directories(include)

# Find liboqs
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBOQS REQUIRED liboqs)

# Alternative: Find liboqs manually if pkg-config fails
if(NOT LIBOQS_FOUND)
    find_path(LIBOQS_INCLUDE_DIR
        NAMES oqs/oqs.h
        PATHS /usr/local/include /usr/include
    )
    
    find_library(LIBOQS_LIBRARY
        NAMES oqs
        PATHS /usr/local/lib /usr/lib
    )
    
    if(LIBOQS_INCLUDE_DIR AND LIBOQS_LIBRARY)
        set(LIBOQS_FOUND TRUE)
        set(LIBOQS_INCLUDE_DIRS ${LIBOQS_INCLUDE_DIR})
        set(LIBOQS_LIBRARIES ${LIBOQS_LIBRARY})
    endif()
endif()

if(NOT LIBOQS_FOUND)
    message(FATAL_ERROR "liboqs not found. Please install liboqs first.")
endif()

# Source files
set(PQC_SOURCES
    src/secure_crypto.c
    src/api.c
    src/rng.c
    src/ultra_constrained.c
    src/security_hardening.c
)

# Create static library
add_library(pqc_static STATIC ${PQC_SOURCES})
set_target_properties(pqc_static PROPERTIES
    OUTPUT_NAME pqc
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)
target_include_directories(pqc_static PUBLIC ${LIBOQS_INCLUDE_DIRS})
target_link_libraries(pqc_static ${LIBOQS_LIBRARIES})

# Create shared library
add_library(pqc_shared SHARED ${PQC_SOURCES})
set_target_properties(pqc_shared PROPERTIES
    OUTPUT_NAME pqc
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)
target_include_directories(pqc_shared PUBLIC ${LIBOQS_INCLUDE_DIRS})
target_link_libraries(pqc_shared ${LIBOQS_LIBRARIES})

# Install targets
install(TARGETS pqc_static pqc_shared
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

# Install headers
install(FILES include/pqc.h
    DESTINATION include
)

# Examples
option(BUILD_EXAMPLES "Build example applications" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# liboqs integration
add_subdirectory(deps/liboqs)

# Benchmarks
option(BUILD_BENCHMARKS "Build benchmark tools" ON)
if(BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()

# Tests
option(BUILD_TESTS "Build test suite" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Cross-compilation support
if(CMAKE_CROSSCOMPILING)
    message(STATUS "Cross-compiling for ${CMAKE_SYSTEM_PROCESSOR}")
    
    # ESP32 specific settings
    if(CMAKE_SYSTEM_PROCESSOR STREQUAL "xtensa")
        add_compile_definitions(ESP32)
        add_compile_options(-mlongcalls)
    endif()
    
    # ARM specific settings
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
        add_compile_definitions(ARM)
        if(CMAKE_SYSTEM_PROCESSOR STREQUAL "armv7")
            add_compile_options(-march=armv7-a -mfpu=neon)
        endif()
    endif()
    
    # RISC-V specific settings
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "riscv")
        add_compile_definitions(RISCV)
    endif()
endif()

# Package configuration
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/PQCConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PQCConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/PQCConfig.cmake"
    INSTALL_DESTINATION lib/cmake/PQC
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/PQCConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/PQCConfigVersion.cmake"
    DESTINATION lib/cmake/PQC
)

# Documentation
option(BUILD_DOCS "Build documentation" OFF)
if(BUILD_DOCS)
    find_package(Doxygen)
    if(DOXYGEN_FOUND)
        configure_file(${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in
                       ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)
        add_custom_target(docs
            ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Generating API documentation with Doxygen" VERBATIM
        )
    endif()
endif()

# Print configuration summary
message(STATUS "")
message(STATUS "Configuration Summary:")
message(STATUS "  Project: ${PROJECT_NAME} ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C compiler: ${CMAKE_C_COMPILER}")
message(STATUS "  Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Build examples: ${BUILD_EXAMPLES}")
message(STATUS "  Build benchmarks: ${BUILD_BENCHMARKS}")
message(STATUS "  Build tests: ${BUILD_TESTS}")
message(STATUS "  Build docs: ${BUILD_DOCS}")
message(STATUS "")
