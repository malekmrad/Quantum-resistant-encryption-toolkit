# liboqs Integration CMakeLists.txt
cmake_minimum_required(VERSION 3.16)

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

# Create liboqs target
if(LIBOQS_FOUND)
    add_library(liboqs::liboqs INTERFACE IMPORTED)
    set_target_properties(liboqs::liboqs PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${LIBOQS_INCLUDE_DIRS}"
        INTERFACE_LINK_LIBRARIES "${LIBOQS_LIBRARIES}"
    )
    
    message(STATUS "Found liboqs: ${LIBOQS_LIBRARIES}")
    message(STATUS "liboqs include dirs: ${LIBOQS_INCLUDE_DIRS}")
else()
    message(FATAL_ERROR "liboqs not found. Please install liboqs first.")
endif()

# Test liboqs integration
add_executable(test_liboqs test_liboqs.c)
target_link_libraries(test_liboqs liboqs::liboqs)

# Install liboqs if building from source
if(BUILD_LIBOQS_FROM_SOURCE)
    include(ExternalProject)
    
    ExternalProject_Add(liboqs
        GIT_REPOSITORY https://github.com/open-quantum-safe/liboqs.git
        GIT_TAG main
        CMAKE_ARGS
            -DCMAKE_BUILD_TYPE=Release
            -DOQS_USE_OPENSSL=ON
            -DOQS_DIST_BUILD=ON
            -DOQS_ENABLE_KEM_kyber_512=ON
            -DOQS_ENABLE_KEM_kyber_768=ON
            -DOQS_ENABLE_KEM_kyber_1024=ON
            -DOQS_ENABLE_SIG_dilithium_2=ON
            -DOQS_ENABLE_SIG_dilithium_3=ON
            -DOQS_ENABLE_SIG_dilithium_5=ON
        INSTALL_DIR ${CMAKE_INSTALL_PREFIX}
    )
endif()
