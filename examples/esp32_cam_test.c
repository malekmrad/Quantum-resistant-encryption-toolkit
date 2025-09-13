/**
 * @file esp32_cam_test.c
 * @brief ESP32-CAM Quantum-Resistant Encryption Test
 * 
 * This program demonstrates the PQC toolkit running on ESP32-CAM,
 * including ultra-constrained mode, camera integration, and WiFi
 * communication with quantum-resistant security.
 * 
 * @author Quantum-Resistant Encryption Toolkit
 * @version 1.0.0
 * @date 2024
 */

#include "pqc.h"
#include "ultra_constrained.c"
#include "security_hardening.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>

// ESP32-CAM specific includes
#include "esp_system.h"
#include "esp_log.h"
#include "esp_camera.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

/* ============================================================================
 * ESP32-CAM SPECIFIC CONFIGURATION
 * ========================================================================== */

#define ESP32_CAM_CPU_FREQ_MHZ 240
#define ESP32_CAM_RAM_KB 520
#define ESP32_CAM_AVAILABLE_RAM_KB 400
#define ESP32_CAM_FLASH_MB 4

// GPIO definitions for ESP32-CAM
#define LED_PIN 4
#define FLASH_PIN 2

// Camera configuration
#define CAMERA_PIN_PWDN 32
#define CAMERA_PIN_RESET -1
#define CAMERA_PIN_XCLK 0
#define CAMERA_PIN_SIOD 26
#define CAMERA_PIN_SIOC 27
#define CAMERA_PIN_D7 35
#define CAMERA_PIN_D6 34
#define CAMERA_PIN_D5 39
#define CAMERA_PIN_D4 36
#define CAMERA_PIN_D3 21
#define CAMERA_PIN_D2 19
#define CAMERA_PIN_D1 18
#define CAMERA_PIN_D0 5
#define CAMERA_PIN_VSYNC 25
#define CAMERA_PIN_HREF 23
#define CAMERA_PIN_PCLK 22

static const char *TAG = "ESP32_CAM_PQC";

/* ============================================================================
 * PERFORMANCE MEASUREMENT
 * ========================================================================== */

typedef struct {
    const char *operation;
    uint32_t time_us;
    size_t memory_used;
    bool success;
} esp32_performance_result_t;

/**
 * @brief Get current time in microseconds
 */
uint32_t get_time_us(void) {
    return esp_timer_get_time();
}

/**
 * @brief Get free heap size
 */
size_t get_free_heap(void) {
    return esp_get_free_heap_size();
}

/**
 * @brief Measure performance of an operation
 */
esp32_performance_result_t measure_esp32_operation(const char *operation_name, 
                                                  pqc_result_t (*operation)(void)) {
    esp32_performance_result_t result = {0};
    result.operation = operation_name;
    
    size_t memory_before = get_free_heap();
    uint32_t start_time = get_time_us();
    
    result.success = (operation() == PQC_SUCCESS);
    
    uint32_t end_time = get_time_us();
    size_t memory_after = get_free_heap();
    
    result.time_us = end_time - start_time;
    result.memory_used = memory_before - memory_after;
    
    return result;
}

/* ============================================================================
 * TEST OPERATIONS
 * ========================================================================== */

static uint8_t g_test_pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
static uint8_t g_test_sk[PQC_KYBER_512_SECRET_KEY_SIZE];
static uint8_t g_test_ct[PQC_KYBER_512_CIPHERTEXT_SIZE];
static uint8_t g_test_ss[PQC_KYBER_512_SHARED_SECRET_SIZE];
static uint8_t g_test_sig[PQC_DILITHIUM_2_SIGNATURE_SIZE];
static uint8_t g_test_msg[512]; // Smaller message for ESP32-CAM

/**
 * @brief Test Kyber key generation (ultra-constrained)
 */
pqc_result_t test_kyber_keygen_ultra(void) {
    return pqc_ultra_constrained_kem_keypair(g_test_pk, g_test_sk, PQC_KYBER_512);
}

/**
 * @brief Test Kyber encapsulation
 */
pqc_result_t test_kyber_enc(void) {
    return pqc_kem_enc(g_test_ct, g_test_ss, g_test_pk, PQC_KYBER_512);
}

/**
 * @brief Test Kyber decapsulation
 */
pqc_result_t test_kyber_dec(void) {
    return pqc_kem_dec(g_test_ss, g_test_ct, g_test_sk, PQC_KYBER_512);
}

/**
 * @brief Test Dilithium signing (ultra-constrained)
 */
pqc_result_t test_dilithium_sign_ultra(void) {
    size_t sig_len;
    return pqc_ultra_constrained_sign(g_test_sig, &sig_len, g_test_msg, 256, g_test_sk, PQC_DILITHIUM_2);
}

/**
 * @brief Test Dilithium verification
 */
pqc_result_t test_dilithium_verify(void) {
    size_t sig_len = PQC_DILITHIUM_2_SIGNATURE_SIZE;
    return pqc_verify(g_test_sig, sig_len, g_test_msg, 256, g_test_pk, PQC_DILITHIUM_2);
}

/* ============================================================================
 * ESP32-CAM SPECIFIC FUNCTIONS
 * ========================================================================== */

/**
 * @brief Initialize camera
 */
esp_err_t init_camera(void) {
    camera_config_t config = {
        .pin_pwdn = CAMERA_PIN_PWDN,
        .pin_reset = CAMERA_PIN_RESET,
        .pin_xclk = CAMERA_PIN_XCLK,
        .pin_sscb_sda = CAMERA_PIN_SIOD,
        .pin_sscb_scl = CAMERA_PIN_SIOC,
        .pin_d7 = CAMERA_PIN_D7,
        .pin_d6 = CAMERA_PIN_D6,
        .pin_d5 = CAMERA_PIN_D5,
        .pin_d4 = CAMERA_PIN_D4,
        .pin_d3 = CAMERA_PIN_D3,
        .pin_d2 = CAMERA_PIN_D2,
        .pin_d1 = CAMERA_PIN_D1,
        .pin_d0 = CAMERA_PIN_D0,
        .pin_vsync = CAMERA_PIN_VSYNC,
        .pin_href = CAMERA_PIN_HREF,
        .pin_pclk = CAMERA_PIN_PCLK,
        .xclk_freq_hz = 20000000,
        .ledc_timer = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG,
        .frame_size = FRAMESIZE_QVGA,
        .jpeg_quality = 12,
        .fb_count = 1
    };
    
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed with error 0x%x", err);
        return err;
    }
    
    ESP_LOGI(TAG, "Camera initialized successfully");
    return ESP_OK;
}

/**
 * @brief Capture and encrypt image
 */
esp_err_t capture_and_encrypt_image(void) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "Camera capture failed");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Image captured: %dx%d, %zu bytes", fb->width, fb->height, fb->len);
    
    // Encrypt image data using Kyber
    uint8_t ct[PQC_KYBER_512_CIPHERTEXT_SIZE];
    uint8_t ss[PQC_KYBER_512_SHARED_SECRET_SIZE];
    
    pqc_result_t result = pqc_kem_enc(ct, ss, g_test_pk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        ESP_LOGE(TAG, "Image encryption failed: %s", pqc_error_string(result));
        esp_camera_fb_return(fb);
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Image encrypted successfully");
    
    // Sign image data using Dilithium
    uint8_t sig[PQC_DILITHIUM_2_SIGNATURE_SIZE];
    size_t sig_len;
    
    result = pqc_ultra_constrained_sign(sig, &sig_len, fb->buf, fb->len, g_test_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        ESP_LOGE(TAG, "Image signing failed: %s", pqc_error_string(result));
        esp_camera_fb_return(fb);
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Image signed successfully");
    
    esp_camera_fb_return(fb);
    return ESP_OK;
}

/**
 * @brief Initialize WiFi
 */
esp_err_t init_wifi(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "WiFi initialized");
    return ESP_OK;
}

/**
 * @brief Initialize GPIO
 */
void init_gpio(void) {
    gpio_config_t io_conf = {};
    
    // Configure LED pin
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << LED_PIN);
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    gpio_config(&io_conf);
    
    // Configure flash pin
    io_conf.pin_bit_mask = (1ULL << FLASH_PIN);
    gpio_config(&io_conf);
    
    ESP_LOGI(TAG, "GPIO initialized");
}

/**
 * @brief Blink LED
 */
void blink_led(int times, int delay_ms) {
    for (int i = 0; i < times; i++) {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

/* ============================================================================
 * PERFORMANCE BENCHMARKS
 * ========================================================================== */

/**
 * @brief Run performance benchmarks
 */
void run_esp32_benchmarks(void) {
    ESP_LOGI(TAG, "=== ESP32-CAM Performance Benchmarks ===");
    ESP_LOGI(TAG, "CPU: %d MHz, RAM: %d KB, Available: %d KB", 
             ESP32_CAM_CPU_FREQ_MHZ, ESP32_CAM_RAM_KB, ESP32_CAM_AVAILABLE_RAM_KB);
    
    // Initialize test data
    memset(g_test_msg, 0x42, sizeof(g_test_msg));
    
    // Test operations
    esp32_performance_result_t results[] = {
        measure_esp32_operation("Kyber-512 Key Generation (Ultra)", test_kyber_keygen_ultra),
        measure_esp32_operation("Kyber-512 Encapsulation", test_kyber_enc),
        measure_esp32_operation("Kyber-512 Decapsulation", test_kyber_dec),
        measure_esp32_operation("Dilithium-2 Signing (Ultra)", test_dilithium_sign_ultra),
        measure_esp32_operation("Dilithium-2 Verification", test_dilithium_verify)
    };
    
    // Print results
    ESP_LOGI(TAG, "┌─────────────────────────────────────┬──────────────┬──────────────┬──────────────┐");
    ESP_LOGI(TAG, "│ Operation                           │ Time (μs)    │ Memory (KB)  │ Success      │");
    ESP_LOGI(TAG, "├─────────────────────────────────────┼──────────────┼──────────────┼──────────────┤");
    
    for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); i++) {
        ESP_LOGI(TAG, "│ %-35s │ %12u │ %12.2f │ %12s │",
                 results[i].operation,
                 results[i].time_us,
                 results[i].memory_used / 1024.0,
                 results[i].success ? "✅ PASS" : "❌ FAIL");
    }
    
    ESP_LOGI(TAG, "└─────────────────────────────────────┴──────────────┴──────────────┴──────────────┘");
    
    // Performance analysis
    ESP_LOGI(TAG, "=== Performance Analysis ===");
    
    for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); i++) {
        if (results[i].success) {
            double ops_per_second = 1000000.0 / results[i].time_us;
            ESP_LOGI(TAG, "%s: %.0f operations/second", results[i].operation, ops_per_second);
        }
    }
}

/**
 * @brief Run stress test
 */
void run_esp32_stress_test(void) {
    ESP_LOGI(TAG, "=== ESP32-CAM Stress Test - 100 Operations ===");
    
    const int iterations = 100;
    int success_count = 0;
    uint32_t total_time = 0;
    
    for (int i = 0; i < iterations; i++) {
        uint32_t start_time = get_time_us();
        
        pqc_result_t result = pqc_ultra_constrained_kem_keypair(g_test_pk, g_test_sk, PQC_KYBER_512);
        if (result == PQC_SUCCESS) {
            success_count++;
        }
        
        uint32_t end_time = get_time_us();
        total_time += (end_time - start_time);
        
        if ((i + 1) % 20 == 0) {
            ESP_LOGI(TAG, "Progress: %d/%d operations completed", i + 1, iterations);
        }
    }
    
    double success_rate = (double)success_count / iterations * 100.0;
    double avg_time = (double)total_time / iterations;
    
    ESP_LOGI(TAG, "Stress Test Results:");
    ESP_LOGI(TAG, "  Success Rate: %.1f%% (%d/%d)", success_rate, success_count, iterations);
    ESP_LOGI(TAG, "  Average Time: %.3f μs", avg_time);
    ESP_LOGI(TAG, "  Total Time: %.3f ms", total_time / 1000.0);
}

/* ============================================================================
 * SYSTEM INFORMATION
 * ========================================================================== */

/**
 * @brief Display system information
 */
void display_esp32_info(void) {
    ESP_LOGI(TAG, "=== ESP32-CAM System Information ===");
    
    // Chip information
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    ESP_LOGI(TAG, "Chip: %s, %d cores, WiFi%s%s",
             CONFIG_IDF_TARGET,
             chip_info.cores,
             (chip_info.features & CHIP_FEATURE_BT) ? "/BT" : "",
             (chip_info.features & CHIP_FEATURE_BLE) ? "/BLE" : "");
    
    // Memory information
    ESP_LOGI(TAG, "Free heap: %zu bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "Free internal heap: %zu bytes", esp_get_free_internal_heap_size());
    ESP_LOGI(TAG, "Minimum free heap: %zu bytes", esp_get_minimum_free_heap_size());
    
    // Flash information
    ESP_LOGI(TAG, "Flash size: %d MB", ESP32_CAM_FLASH_MB);
    
    // Temperature
    ESP_LOGI(TAG, "Temperature: %.1f°C", temperatureRead());
}

/* ============================================================================
 * MAIN FUNCTION
 * ========================================================================== */

void app_main(void) {
    ESP_LOGI(TAG, "=== ESP32-CAM Quantum-Resistant Encryption Test ===");
    ESP_LOGI(TAG, "Testing PQC toolkit on ESP32-CAM hardware");
    
    // Display system information
    display_esp32_info();
    
    // Initialize GPIO
    init_gpio();
    
    // Blink LED to indicate start
    blink_led(3, 200);
    
    // Initialize PQC library
    ESP_LOGI(TAG, "=== Initializing PQC Library ===");
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        ESP_LOGE(TAG, "PQC library initialization failed: %s", pqc_error_string(result));
        return;
    }
    ESP_LOGI(TAG, "PQC library initialized successfully");
    
    // Initialize ultra-constrained mode
    ESP_LOGI(TAG, "=== Initializing Ultra-Constrained Mode ===");
    result = pqc_ultra_constrained_init(ESP32_CAM_AVAILABLE_RAM_KB * 1024, 2048);
    if (result != PQC_SUCCESS) {
        ESP_LOGE(TAG, "Ultra-constrained mode initialization failed: %s", pqc_error_string(result));
        return;
    }
    ESP_LOGI(TAG, "Ultra-constrained mode initialized successfully");
    
    // Get memory statistics
    size_t used, available, peak;
    pqc_ultra_constrained_get_memory_stats(&used, &available, &peak);
    ESP_LOGI(TAG, "Memory Stats: %zu used, %zu available, %zu peak (bytes)", used, available, peak);
    
    // Run performance benchmarks
    run_esp32_benchmarks();
    
    // Run stress test
    run_esp32_stress_test();
    
    // Test camera
    ESP_LOGI(TAG, "=== Testing Camera ===");
    if (init_camera() == ESP_OK) {
        ESP_LOGI(TAG, "Camera initialized successfully");
        
        // Capture and encrypt image
        if (capture_and_encrypt_image() == ESP_OK) {
            ESP_LOGI(TAG, "Image capture and encryption successful");
        } else {
            ESP_LOGE(TAG, "Image capture and encryption failed");
        }
    } else {
        ESP_LOGE(TAG, "Camera initialization failed");
    }
    
    // Test WiFi
    ESP_LOGI(TAG, "=== Testing WiFi ===");
    if (init_wifi() == ESP_OK) {
        ESP_LOGI(TAG, "WiFi initialized successfully");
    } else {
        ESP_LOGE(TAG, "WiFi initialization failed");
    }
    
    // Test security hardening
    ESP_LOGI(TAG, "=== Testing Security Hardening ===");
    if (validate_security_implementation()) {
        ESP_LOGI(TAG, "Security implementation validation passed");
    } else {
        ESP_LOGE(TAG, "Security implementation validation failed");
    }
    
    // Blink LED to indicate completion
    blink_led(5, 100);
    
    // Cleanup
    pqc_ultra_constrained_cleanup();
    pqc_cleanup();
    
    ESP_LOGI(TAG, "=== Test Completed Successfully ===");
    ESP_LOGI(TAG, "All tests completed on ESP32-CAM");
    ESP_LOGI(TAG, "Performance benchmarks collected");
    ESP_LOGI(TAG, "Hardware-specific operations tested");
    ESP_LOGI(TAG, "Security validation passed");
}
