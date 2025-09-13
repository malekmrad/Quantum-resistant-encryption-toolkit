# Integration Guide

This guide provides comprehensive instructions for integrating the Quantum-Resistant Encryption Toolkit into your IoT projects, including step-by-step examples, best practices, and troubleshooting.

## Table of Contents

- [Quick Start](#quick-start)
- [Platform-Specific Integration](#platform-specific-integration)
- [Memory Management](#memory-management)
- [Power Optimization](#power-optimization)
- [Security Configuration](#security-configuration)
- [Real-World Examples](#real-world-examples)
- [Troubleshooting](#troubleshooting)
- [Performance Tuning](#performance-tuning)

## Quick Start

### 1. Basic Integration

```c
#include "pqc.h"

int main(void) {
    // Initialize the library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("Initialization failed: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Generate keys
    uint8_t pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_768_SECRET_KEY_SIZE];
    result = pqc_kem_keypair(pk, sk, PQC_KYBER_768);
    
    // Use the keys...
    
    // Cleanup
    pqc_cleanup();
    return 0;
}
```

### 2. CMake Integration

```cmake
# Find the PQC library
find_package(PQC REQUIRED)

# Link your target
target_link_libraries(your_target pqc)

# Or use pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQC REQUIRED pqc)
target_link_libraries(your_target ${PQC_LIBRARIES})
target_include_directories(your_target PRIVATE ${PQC_INCLUDE_DIRS})
target_compile_options(your_target PRIVATE ${PQC_CFLAGS_OTHER})
```

### 3. Makefile Integration

```makefile
# Add to your Makefile
CFLAGS += -I/usr/local/include
LDFLAGS += -L/usr/local/lib -lpqc

your_target: your_source.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)
```

## Platform-Specific Integration

### ESP32 Integration

```c
#include "pqc.h"
#include "esp_system.h"
#include "esp_log.h"

static const char *TAG = "PQC_DEMO";

void app_main(void) {
    // Initialize ESP32
    esp_log_level_set(TAG, ESP_LOG_INFO);
    
    // Initialize PQC with ESP32-specific settings
    pqc_result_t result = pqc_ultra_constrained_init(400000, 8192); // 400KB RAM, 8KB stack
    if (result != PQC_SUCCESS) {
        ESP_LOGE(TAG, "PQC initialization failed: %s", pqc_error_string(result));
        return;
    }
    
    // Generate keys
    uint8_t pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_512_SECRET_KEY_SIZE];
    result = pqc_ultra_constrained_kem_keypair(pk, sk, PQC_KYBER_512);
    
    if (result == PQC_SUCCESS) {
        ESP_LOGI(TAG, "Keys generated successfully");
    }
    
    pqc_ultra_constrained_cleanup();
}
```

**ESP32 Build Configuration:**
```cmake
# ESP-IDF CMakeLists.txt
idf_component_register(
    SRCS "your_source.c"
    INCLUDE_DIRS "."
    REQUIRES "esp_system"
)

# Add PQC library
target_link_libraries(${COMPONENT_LIB} INTERFACE pqc)
```

### STM32 Integration

```c
#include "pqc.h"
#include "stm32h7xx_hal.h"

int main(void) {
    // Initialize STM32
    HAL_Init();
    SystemClock_Config();
    
    // Initialize PQC for STM32
    pqc_result_t result = pqc_ultra_constrained_init(800000, 4096); // 800KB RAM, 4KB stack
    if (result != PQC_SUCCESS) {
        // Handle error
        return 1;
    }
    
    // Use PQC functions...
    
    pqc_ultra_constrained_cleanup();
    return 0;
}
```

**STM32 Makefile:**
```makefile
# Add to your Makefile
CFLAGS += -I$(PQC_ROOT)/include
LDFLAGS += -L$(PQC_ROOT)/lib -lpqc

# Cross-compilation
CC = arm-none-eabi-gcc
CFLAGS += -mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard
```

### Raspberry Pi Integration

```c
#include "pqc.h"
#include <wiringPi.h>

int main(void) {
    // Initialize WiringPi
    wiringPiSetup();
    
    // Initialize PQC
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("PQC initialization failed: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Use PQC functions...
    
    pqc_cleanup();
    return 0;
}
```

## Memory Management

### Static Memory Allocation

For ultra-constrained devices, use static memory allocation:

```c
#include "pqc.h"

// Static buffers
static uint8_t g_pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
static uint8_t g_sk[PQC_KYBER_768_SECRET_KEY_SIZE];
static uint8_t g_ct[PQC_KYBER_768_CIPHERTEXT_SIZE];
static uint8_t g_ss[PQC_KYBER_768_SHARED_SECRET_SIZE];

int main(void) {
    pqc_init();
    
    // Use static buffers
    pqc_result_t result = pqc_kem_keypair(g_pk, g_sk, PQC_KYBER_768);
    if (result == PQC_SUCCESS) {
        result = pqc_kem_enc(g_ct, g_ss, g_pk, PQC_KYBER_768);
    }
    
    pqc_cleanup();
    return 0;
}
```

### Memory Pool Management

```c
#include "pqc.h"

#define MEMORY_POOL_SIZE 32768
static uint8_t g_memory_pool[MEMORY_POOL_SIZE];

int main(void) {
    // Initialize with custom memory pool
    pqc_result_t result = pqc_ultra_constrained_init(MEMORY_POOL_SIZE, 2048);
    if (result != PQC_SUCCESS) {
        return 1;
    }
    
    // Check memory usage
    size_t used, available, peak;
    pqc_ultra_constrained_get_memory_stats(&used, &available, &peak);
    
    printf("Memory: %zu used, %zu available, %zu peak\n", used, available, peak);
    
    pqc_ultra_constrained_cleanup();
    return 0;
}
```

## Power Optimization

### Low-Power Mode

```c
#include "pqc.h"

void low_power_operation(void) {
    // Use Kyber-512 for lowest power consumption
    uint8_t pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_512_SECRET_KEY_SIZE];
    
    // Generate keys once and reuse
    pqc_result_t result = pqc_kem_keypair(pk, sk, PQC_KYBER_512);
    
    // Use keys for multiple operations
    for (int i = 0; i < 100; i++) {
        uint8_t ct[PQC_KYBER_512_CIPHERTEXT_SIZE];
        uint8_t ss[PQC_KYBER_512_SHARED_SECRET_SIZE];
        
        pqc_kem_enc(ct, ss, pk, PQC_KYBER_512);
        
        // Sleep between operations to save power
        usleep(1000); // 1ms
    }
}
```

### Battery Life Estimation

```c
#include "pqc.h"

double estimate_battery_life(uint32_t battery_capacity_mah, uint32_t base_current_ua) {
    // Estimate current consumption
    uint32_t kyber_current = base_current_ua + 2000;  // +2mA for Kyber-512
    uint32_t dilithium_current = base_current_ua + 3000; // +3mA for Dilithium-2
    
    // Calculate battery life in hours
    double kyber_life = (battery_capacity_mah * 1000.0) / kyber_current;
    double dilithium_life = (battery_capacity_mah * 1000.0) / dilithium_current;
    
    printf("Battery life with Kyber-512: %.1f hours\n", kyber_life);
    printf("Battery life with Dilithium-2: %.1f hours\n", dilithium_life);
    
    return kyber_life;
}
```

## Security Configuration

### Side-Channel Protection

```c
#include "pqc.h"
#include "security_hardening.c"

int main(void) {
    pqc_init();
    
    // Use secure implementations
    uint8_t pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_768_SECRET_KEY_SIZE];
    
    // Secure key generation with side-channel protection
    pqc_result_t result = secure_kyber_keygen(pk, sk, PQC_KYBER_768);
    
    if (result == PQC_SUCCESS) {
        // Use secure encapsulation
        uint8_t ct[PQC_KYBER_768_CIPHERTEXT_SIZE];
        uint8_t ss[PQC_KYBER_768_SHARED_SECRET_SIZE];
        
        result = secure_kyber_enc(ct, ss, pk, PQC_KYBER_768);
    }
    
    pqc_cleanup();
    return 0;
}
```

### RNG Quality Assessment

```c
#include "pqc.h"

bool validate_rng_quality(void) {
    uint8_t test_data[1000];
    pqc_result_t result = pqc_rng_bytes(test_data, sizeof(test_data));
    
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    // Assess RNG quality
    rng_quality_metrics_t metrics = assess_rng_quality(test_data, sizeof(test_data));
    
    printf("RNG Quality Assessment:\n");
    printf("  Entropy: %.2f bits\n", metrics.entropy_estimate);
    printf("  Frequency test: %s\n", metrics.passes_frequency_test ? "PASS" : "FAIL");
    printf("  Runs test: %s\n", metrics.passes_runs_test ? "PASS" : "FAIL");
    
    return metrics.passes_frequency_test && metrics.passes_runs_test;
}
```

## Real-World Examples

### IoT Sensor Node

```c
#include "pqc.h"
#include "ultra_constrained.c"

typedef struct {
    char device_id[16];
    uint8_t kyber_pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_512_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_2_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_2_SECRET_KEY_SIZE];
    uint32_t battery_level;
} sensor_node_t;

bool initialize_sensor_node(sensor_node_t *node) {
    // Initialize ultra-constrained mode
    pqc_result_t result = pqc_ultra_constrained_init(25000, 2048); // 25KB RAM, 2KB stack
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    // Generate keys
    result = pqc_ultra_constrained_kem_keypair(node->kyber_pk, node->kyber_sk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    result = pqc_sign_keypair(node->dilithium_pk, node->dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    return true;
}

bool send_secure_data(sensor_node_t *node, const uint8_t *data, size_t data_len) {
    // Sign the data
    uint8_t signature[PQC_DILITHIUM_2_SIGNATURE_SIZE];
    size_t sig_len;
    
    pqc_result_t result = pqc_ultra_constrained_sign(signature, &sig_len, data, data_len,
                                                    node->dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    // Send data and signature
    // Implementation depends on your communication protocol
    
    return true;
}
```

### Gateway Integration

```c
#include "pqc.h"

typedef struct {
    char gateway_id[16];
    uint8_t kyber_pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_768_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_3_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_3_SECRET_KEY_SIZE];
} gateway_t;

bool initialize_gateway(gateway_t *gateway) {
    pqc_init();
    
    // Generate keys
    pqc_result_t result = pqc_kem_keypair(gateway->kyber_pk, gateway->kyber_sk, PQC_KYBER_768);
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    result = pqc_sign_keypair(gateway->dilithium_pk, gateway->dilithium_sk, PQC_DILITHIUM_3);
    if (result != PQC_SUCCESS) {
        return false;
    }
    
    return true;
}

bool verify_sensor_data(const uint8_t *data, size_t data_len, 
                       const uint8_t *signature, size_t sig_len,
                       const uint8_t *sensor_pk) {
    pqc_result_t result = pqc_verify(signature, sig_len, data, data_len,
                                     sensor_pk, PQC_DILITHIUM_2);
    return result == PQC_SUCCESS;
}
```

## Troubleshooting

### Common Issues

#### 1. Memory Allocation Failures

**Problem**: `PQC_ERROR_MEMORY_ALLOCATION`

**Solutions**:
- Use static memory allocation
- Reduce security level (Kyber-512 instead of Kyber-768)
- Use ultra-constrained mode
- Check available memory

```c
// Check available memory
size_t used, available, peak;
pqc_ultra_constrained_get_memory_stats(&used, &available, &peak);
printf("Available memory: %zu bytes\n", available);
```

#### 2. RNG Failures

**Problem**: `PQC_ERROR_RNG_FAILED`

**Solutions**:
- Check hardware RNG availability
- Use software RNG fallback
- Validate RNG quality

```c
// Check RNG availability
if (pqc_rng_hardware_available()) {
    printf("Hardware RNG available\n");
} else {
    printf("Using software RNG\n");
}
```

#### 3. Performance Issues

**Problem**: Slow operations

**Solutions**:
- Use lower security levels
- Enable compiler optimizations
- Use hardware acceleration
- Profile your application

```c
// Profile operations
struct timeval start, end;
gettimeofday(&start, NULL);

pqc_kem_keypair(pk, sk, PQC_KYBER_768);

gettimeofday(&end, NULL);
double time_ms = (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_usec - start.tv_usec) / 1000.0;
printf("Key generation took %.3f ms\n", time_ms);
```

### Debug Mode

Enable debug mode for detailed error information:

```c
#define PQC_DEBUG 1
#include "pqc.h"

int main(void) {
    pqc_init();
    
    // Debug information will be printed to stderr
    // ...
    
    pqc_cleanup();
    return 0;
}
```

## Performance Tuning

### Compiler Optimizations

```makefile
# Optimize for size
CFLAGS += -Os -flto

# Optimize for speed
CFLAGS += -O3 -march=native -mtune=native

# Optimize for embedded
CFLAGS += -Os -ffunction-sections -fdata-sections
LDFLAGS += -Wl,--gc-sections
```

### Algorithm Selection

| Use Case | Recommended Algorithm | Reason |
|----------|----------------------|---------|
| Ultra-constrained devices | Kyber-512 + Dilithium-2 | Smallest memory footprint |
| Standard IoT devices | Kyber-768 + Dilithium-3 | Good balance of security and performance |
| High-security applications | Kyber-1024 + Dilithium-5 | Maximum security |
| Battery-powered devices | Kyber-512 + Dilithium-2 | Lowest power consumption |

### Memory Optimization

```c
// Use const for read-only data
static const uint8_t g_const_data[] = {0x01, 0x02, 0x03};

// Use static for persistent data
static uint8_t g_persistent_data[1024];

// Use stack for temporary data
void function(void) {
    uint8_t temp_data[256]; // Stack allocation
    // Use temp_data...
} // Automatically freed
```

### Power Optimization

```c
// Batch operations to reduce wake-up cycles
void batch_operations(void) {
    // Wake up once
    wake_up_device();
    
    // Perform multiple operations
    for (int i = 0; i < 10; i++) {
        perform_crypto_operation();
    }
    
    // Sleep
    sleep_device();
}
```

This integration guide provides comprehensive instructions for integrating the Quantum-Resistant Encryption Toolkit into your IoT projects. For additional support, please refer to the API documentation or contact the development team.
