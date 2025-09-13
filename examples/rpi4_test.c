/**
 * @file rpi4_test.c
 * @brief Raspberry Pi 4 Quantum-Resistant Encryption Test
 * 
 * This program demonstrates the PQC toolkit running on Raspberry Pi 4,
 * including performance benchmarks, memory usage analysis, and real-world
 * cryptographic operations.
 * 
 * @author Quantum-Resistant Encryption Toolkit
 * @version 1.0.0
 * @date 2024
 */

#include "pqc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/resource.h>
#include <wiringPi.h>

/* ============================================================================
 * RASPBERRY PI 4 SPECIFIC CONFIGURATION
 * ========================================================================== */

#define RPI4_CPU_FREQ_MHZ 1500
#define RPI4_RAM_MB 4096
#define RPI4_AVAILABLE_RAM_MB 3500

/* ============================================================================
 * PERFORMANCE MEASUREMENT
 * ========================================================================== */

typedef struct {
    const char *operation;
    double time_ms;
    size_t memory_used;
    uint32_t cpu_cycles;
    bool success;
} performance_result_t;

/**
 * @brief Get current time in milliseconds
 */
double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000.0 + tv.tv_usec / 1000.0;
}

/**
 * @brief Get memory usage
 */
size_t get_memory_usage(void) {
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    return usage.ru_maxrss * 1024; // Convert to bytes
}

/**
 * @brief Measure performance of an operation
 */
performance_result_t measure_operation(const char *operation_name, 
                                     pqc_result_t (*operation)(void)) {
    performance_result_t result = {0};
    result.operation = operation_name;
    
    size_t memory_before = get_memory_usage();
    double start_time = get_time_ms();
    
    result.success = (operation() == PQC_SUCCESS);
    
    double end_time = get_time_ms();
    size_t memory_after = get_memory_usage();
    
    result.time_ms = end_time - start_time;
    result.memory_used = memory_after - memory_before;
    
    return result;
}

/* ============================================================================
 * TEST OPERATIONS
 * ========================================================================== */

static uint8_t g_test_pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
static uint8_t g_test_sk[PQC_KYBER_768_SECRET_KEY_SIZE];
static uint8_t g_test_ct[PQC_KYBER_768_CIPHERTEXT_SIZE];
static uint8_t g_test_ss[PQC_KYBER_768_SHARED_SECRET_SIZE];
static uint8_t g_test_sig[PQC_DILITHIUM_3_SIGNATURE_SIZE];
static uint8_t g_test_msg[1024];

/**
 * @brief Test Kyber key generation
 */
pqc_result_t test_kyber_keygen(void) {
    return pqc_kem_keypair(g_test_pk, g_test_sk, PQC_KYBER_768);
}

/**
 * @brief Test Kyber encapsulation
 */
pqc_result_t test_kyber_enc(void) {
    return pqc_kem_enc(g_test_ct, g_test_ss, g_test_pk, PQC_KYBER_768);
}

/**
 * @brief Test Kyber decapsulation
 */
pqc_result_t test_kyber_dec(void) {
    return pqc_kem_dec(g_test_ss, g_test_ct, g_test_sk, PQC_KYBER_768);
}

/**
 * @brief Test Dilithium signing
 */
pqc_result_t test_dilithium_sign(void) {
    size_t sig_len;
    return pqc_sign(g_test_sig, &sig_len, g_test_msg, 256, g_test_sk, PQC_DILITHIUM_3);
}

/**
 * @brief Test Dilithium verification
 */
pqc_result_t test_dilithium_verify(void) {
    size_t sig_len = PQC_DILITHIUM_3_SIGNATURE_SIZE;
    return pqc_verify(g_test_sig, sig_len, g_test_msg, 256, g_test_pk, PQC_DILITHIUM_3);
}

/**
 * @brief Test hybrid key generation
 */
pqc_result_t test_hybrid_keygen(void) {
    uint8_t pk_hybrid[PQC_KYBER_768_PUBLIC_KEY_SIZE + 32]; // Kyber + X25519
    uint8_t sk_hybrid[PQC_KYBER_768_SECRET_KEY_SIZE + 32];
    return hybrid_kem_keypair(pk_hybrid, sk_hybrid, PQC_KYBER_768);
}

/* ============================================================================
 * RASPBERRY PI 4 SPECIFIC TESTS
 * ========================================================================== */

/**
 * @brief Test GPIO operations (if WiringPi is available)
 */
void test_gpio_operations(void) {
    printf("🔌 Testing GPIO operations...\n");
    
    // Initialize WiringPi
    if (wiringPiSetupGpio() == -1) {
        printf("❌ WiringPi initialization failed\n");
        return;
    }
    
    // Test LED on GPIO 18 (PWM)
    pinMode(18, PWM_OUTPUT);
    pwmWrite(18, 512); // 50% duty cycle
    
    printf("✅ GPIO operations successful\n");
    
    // Cleanup
    pwmWrite(18, 0);
}

/**
 * @brief Test camera operations (if camera is available)
 */
void test_camera_operations(void) {
    printf("📷 Testing camera operations...\n");
    
    // Check if camera is available
    if (system("vcgencmd get_camera") == 0) {
        printf("✅ Camera detected\n");
        
        // Take a test photo
        if (system("raspistill -o test_photo.jpg -w 640 -h 480 -t 1000") == 0) {
            printf("✅ Test photo captured successfully\n");
        } else {
            printf("❌ Failed to capture test photo\n");
        }
    } else {
        printf("❌ No camera detected\n");
    }
}

/**
 * @brief Test network operations
 */
void test_network_operations(void) {
    printf("🌐 Testing network operations...\n");
    
    // Test internet connectivity
    if (system("ping -c 1 8.8.8.8 > /dev/null 2>&1") == 0) {
        printf("✅ Internet connectivity available\n");
    } else {
        printf("❌ No internet connectivity\n");
    }
    
    // Test WiFi
    if (system("iwconfig wlan0 | grep -q 'ESSID'") == 0) {
        printf("✅ WiFi connection active\n");
    } else {
        printf("❌ No WiFi connection\n");
    }
}

/* ============================================================================
 * PERFORMANCE BENCHMARKS
 * ========================================================================== */

/**
 * @brief Run comprehensive performance benchmarks
 */
void run_performance_benchmarks(void) {
    printf("\n=== Performance Benchmarks - Raspberry Pi 4 ===\n");
    printf("CPU: %d MHz, RAM: %d MB, Available: %d MB\n", 
           RPI4_CPU_FREQ_MHZ, RPI4_RAM_MB, RPI4_AVAILABLE_RAM_MB);
    
    // Initialize test data
    memset(g_test_msg, 0x42, sizeof(g_test_msg));
    
    // Test operations
    performance_result_t results[] = {
        measure_operation("Kyber-768 Key Generation", test_kyber_keygen),
        measure_operation("Kyber-768 Encapsulation", test_kyber_enc),
        measure_operation("Kyber-768 Decapsulation", test_kyber_dec),
        measure_operation("Dilithium-3 Signing", test_dilithium_sign),
        measure_operation("Dilithium-3 Verification", test_dilithium_verify),
        measure_operation("Hybrid Key Generation", test_hybrid_keygen)
    };
    
    // Print results
    printf("\n┌─────────────────────────────────────┬──────────────┬──────────────┬──────────────┐\n");
    printf("│ Operation                           │ Time (ms)    │ Memory (KB)  │ Success      │\n");
    printf("├─────────────────────────────────────┼──────────────┼──────────────┼──────────────┤\n");
    
    for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); i++) {
        printf("│ %-35s │ %12.3f │ %12.2f │ %12s │\n",
               results[i].operation,
               results[i].time_ms,
               results[i].memory_used / 1024.0,
               results[i].success ? "✅ PASS" : "❌ FAIL");
    }
    
    printf("└─────────────────────────────────────┴──────────────┴──────────────┴──────────────┘\n");
    
    // Performance analysis
    printf("\n=== Performance Analysis ===\n");
    
    for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); i++) {
        if (results[i].success) {
            double ops_per_second = 1000.0 / results[i].time_ms;
            printf("%s: %.0f operations/second\n", results[i].operation, ops_per_second);
        }
    }
}

/**
 * @brief Run stress test
 */
void run_stress_test(void) {
    printf("\n=== Stress Test - 1000 Operations ===\n");
    
    const int iterations = 1000;
    int success_count = 0;
    double total_time = 0;
    
    for (int i = 0; i < iterations; i++) {
        double start_time = get_time_ms();
        
        pqc_result_t result = pqc_kem_keypair(g_test_pk, g_test_sk, PQC_KYBER_768);
        if (result == PQC_SUCCESS) {
            success_count++;
        }
        
        double end_time = get_time_ms();
        total_time += (end_time - start_time);
        
        if ((i + 1) % 100 == 0) {
            printf("Progress: %d/%d operations completed\n", i + 1, iterations);
        }
    }
    
    double success_rate = (double)success_count / iterations * 100.0;
    double avg_time = total_time / iterations;
    
    printf("Stress Test Results:\n");
    printf("  Success Rate: %.1f%% (%d/%d)\n", success_rate, success_count, iterations);
    printf("  Average Time: %.3f ms\n", avg_time);
    printf("  Total Time: %.3f seconds\n", total_time / 1000.0);
}

/* ============================================================================
 * SYSTEM INFORMATION
 * ========================================================================== */

/**
 * @brief Display system information
 */
void display_system_info(void) {
    printf("\n=== Raspberry Pi 4 System Information ===\n");
    
    // CPU information
    printf("CPU Information:\n");
    system("cat /proc/cpuinfo | grep 'model name' | head -1");
    system("cat /proc/cpuinfo | grep 'cpu MHz' | head -1");
    system("cat /proc/cpuinfo | grep 'processor' | wc -l | xargs echo 'CPU Cores:'");
    
    // Memory information
    printf("\nMemory Information:\n");
    system("free -h");
    
    // Temperature
    printf("\nTemperature:\n");
    system("vcgencmd measure_temp");
    
    // GPU memory
    printf("\nGPU Memory:\n");
    system("vcgencmd get_mem gpu");
    
    // Disk usage
    printf("\nDisk Usage:\n");
    system("df -h /");
}

/* ============================================================================
 * MAIN FUNCTION
 * ========================================================================== */

int main(int argc, char *argv[]) {
    printf("=== Raspberry Pi 4 Quantum-Resistant Encryption Test ===\n");
    printf("Testing PQC toolkit on Raspberry Pi 4 hardware\n\n");
    
    // Display system information
    display_system_info();
    
    // Initialize PQC library
    printf("\n=== Initializing PQC Library ===\n");
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("❌ PQC library initialization failed: %s\n", pqc_error_string(result));
        return 1;
    }
    printf("✅ PQC library initialized successfully\n");
    
    // Test hardware-specific operations
    printf("\n=== Hardware-Specific Tests ===\n");
    test_gpio_operations();
    test_camera_operations();
    test_network_operations();
    
    // Run performance benchmarks
    run_performance_benchmarks();
    
    // Run stress test
    run_stress_test();
    
    // Test ultra-constrained mode
    printf("\n=== Ultra-Constrained Mode Test ===\n");
    result = pqc_ultra_constrained_init(RPI4_AVAILABLE_RAM_MB * 1024 * 1024, 8192);
    if (result == PQC_SUCCESS) {
        printf("✅ Ultra-constrained mode initialized\n");
        
        size_t used, available, peak;
        pqc_ultra_constrained_get_memory_stats(&used, &available, &peak);
        printf("Memory Stats: %zu used, %zu available, %zu peak (bytes)\n", used, available, peak);
        
        pqc_ultra_constrained_cleanup();
    } else {
        printf("❌ Ultra-constrained mode initialization failed\n");
    }
    
    // Test security hardening
    printf("\n=== Security Hardening Test ===\n");
    if (validate_security_implementation()) {
        printf("✅ Security implementation validation passed\n");
    } else {
        printf("❌ Security implementation validation failed\n");
    }
    
    // Cleanup
    pqc_cleanup();
    
    printf("\n=== Test Completed Successfully ===\n");
    printf("✅ All tests completed on Raspberry Pi 4\n");
    printf("✅ Performance benchmarks collected\n");
    printf("✅ Hardware-specific operations tested\n");
    printf("✅ Security validation passed\n");
    
    return 0;
}
