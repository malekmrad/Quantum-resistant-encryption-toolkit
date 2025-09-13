/**
 * @file ota_update.c
 * @brief OTA Firmware Update with Quantum-Resistant Signatures
 * 
 * This example demonstrates how to use the Quantum-Resistant Encryption Toolkit
 * for secure Over-The-Air (OTA) firmware updates. It shows how to sign firmware
 * images with Dilithium signatures and verify them on IoT devices before installation.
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
#include <sys/stat.h>

/* ============================================================================
 * FIRMWARE STRUCTURES
 * ========================================================================== */

typedef struct {
    uint32_t version;
    uint32_t size;
    uint32_t checksum;
    uint8_t *data;
    uint8_t signature[PQC_DILITHIUM_3_SIGNATURE_SIZE];
    size_t signature_len;
} firmware_image_t;

typedef struct {
    char device_id[64];
    uint32_t current_version;
    uint8_t dilithium_pk[PQC_DILITHIUM_3_PUBLIC_KEY_SIZE];
    bool update_available;
    firmware_image_t pending_update;
} iot_device_t;

typedef struct {
    char server_id[64];
    uint8_t dilithium_pk[PQC_DILITHIUM_3_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_3_SECRET_KEY_SIZE];
    firmware_image_t *firmware_versions;
    size_t firmware_count;
} ota_server_t;

/* ============================================================================
 * UTILITY FUNCTIONS
 * ========================================================================== */

/**
 * @brief Calculate simple checksum
 */
uint32_t calculate_checksum(const uint8_t *data, size_t len) {
    uint32_t checksum = 0;
    for (size_t i = 0; i < len; i++) {
        checksum += data[i];
        checksum = (checksum << 1) | (checksum >> 31); // Rotate left
    }
    return checksum;
}

/**
 * @brief Generate mock firmware data
 */
void generate_firmware_data(uint8_t *data, size_t len, uint32_t version) {
    // Generate deterministic but realistic firmware data
    srand(version);
    for (size_t i = 0; i < len; i++) {
        data[i] = rand() & 0xFF;
    }
}

/**
 * @brief Print firmware info
 */
void print_firmware_info(const firmware_image_t *firmware) {
    printf("  Version: %u\n", firmware->version);
    printf("  Size: %u bytes\n", firmware->size);
    printf("  Checksum: 0x%08X\n", firmware->checksum);
    printf("  Signature length: %zu bytes\n", firmware->signature_len);
}

/**
 * @brief Print hex data (truncated)
 */
void print_hex_truncated(const char *label, const uint8_t *data, size_t len, size_t max_len) {
    printf("%s: ", label);
    size_t print_len = (len > max_len) ? max_len : len;
    for (size_t i = 0; i < print_len; i++) {
        printf("%02x", data[i]);
    }
    if (len > max_len) {
        printf("... (%zu bytes total)", len);
    }
    printf("\n");
}

/* ============================================================================
 * FIRMWARE MANAGEMENT FUNCTIONS
 * ========================================================================== */

/**
 * @brief Create firmware image
 */
pqc_result_t create_firmware_image(firmware_image_t *firmware, uint32_t version, size_t size) {
    if (!firmware || size == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    firmware->version = version;
    firmware->size = size;
    firmware->data = malloc(size);
    if (!firmware->data) {
        return PQC_ERROR_MEMORY_ALLOCATION;
    }
    
    // Generate firmware data
    generate_firmware_data(firmware->data, size, version);
    
    // Calculate checksum
    firmware->checksum = calculate_checksum(firmware->data, size);
    
    printf("✓ Created firmware image v%u (%zu bytes, checksum: 0x%08X)\n", 
           version, size, firmware->checksum);
    
    return PQC_SUCCESS;
}

/**
 * @brief Sign firmware image
 */
pqc_result_t sign_firmware_image(firmware_image_t *firmware, const uint8_t *signing_key) {
    if (!firmware || !signing_key || !firmware->data) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    // Create message to sign (version + size + checksum + data)
    size_t message_len = sizeof(firmware->version) + sizeof(firmware->size) + 
                        sizeof(firmware->checksum) + firmware->size;
    uint8_t *message = malloc(message_len);
    if (!message) {
        return PQC_ERROR_MEMORY_ALLOCATION;
    }
    
    size_t pos = 0;
    // Add version
    memcpy(message + pos, &firmware->version, sizeof(firmware->version));
    pos += sizeof(firmware->version);
    // Add size
    memcpy(message + pos, &firmware->size, sizeof(firmware->size));
    pos += sizeof(firmware->size);
    // Add checksum
    memcpy(message + pos, &firmware->checksum, sizeof(firmware->checksum));
    pos += sizeof(firmware->checksum);
    // Add data
    memcpy(message + pos, firmware->data, firmware->size);
    
    // Sign the message
    pqc_result_t result = pqc_sign(firmware->signature, &firmware->signature_len, 
                                   message, message_len, signing_key, PQC_DILITHIUM_3);
    
    free(message);
    
    if (result == PQC_SUCCESS) {
        printf("✓ Firmware v%u signed with Dilithium-3\n", firmware->version);
    }
    
    return result;
}

/**
 * @brief Verify firmware image
 */
pqc_result_t verify_firmware_image(const firmware_image_t *firmware, const uint8_t *verification_key) {
    if (!firmware || !verification_key || !firmware->data) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    // Recreate message that was signed
    size_t message_len = sizeof(firmware->version) + sizeof(firmware->size) + 
                        sizeof(firmware->checksum) + firmware->size;
    uint8_t *message = malloc(message_len);
    if (!message) {
        return PQC_ERROR_MEMORY_ALLOCATION;
    }
    
    size_t pos = 0;
    // Add version
    memcpy(message + pos, &firmware->version, sizeof(firmware->version));
    pos += sizeof(firmware->version);
    // Add size
    memcpy(message + pos, &firmware->size, sizeof(firmware->size));
    pos += sizeof(firmware->size);
    // Add checksum
    memcpy(message + pos, &firmware->checksum, sizeof(firmware->checksum));
    pos += sizeof(firmware->checksum);
    // Add data
    memcpy(message + pos, firmware->data, firmware->size);
    
    // Verify signature
    pqc_result_t result = pqc_verify(firmware->signature, firmware->signature_len,
                                     message, message_len, verification_key, PQC_DILITHIUM_3);
    
    free(message);
    
    if (result == PQC_SUCCESS) {
        printf("✓ Firmware v%u signature verified\n", firmware->version);
    } else {
        printf("❌ Firmware v%u signature verification failed\n", firmware->version);
    }
    
    return result;
}

/**
 * @brief Free firmware image
 */
void free_firmware_image(firmware_image_t *firmware) {
    if (firmware && firmware->data) {
        free(firmware->data);
        firmware->data = NULL;
    }
}

/* ============================================================================
 * OTA SERVER FUNCTIONS
 * ========================================================================== */

/**
 * @brief Initialize OTA server
 */
pqc_result_t init_ota_server(ota_server_t *server, const char *server_id) {
    if (!server || !server_id) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    strncpy(server->server_id, server_id, sizeof(server->server_id) - 1);
    server->server_id[sizeof(server->server_id) - 1] = '\0';
    server->firmware_versions = NULL;
    server->firmware_count = 0;
    
    // Generate Dilithium key pair for signing
    pqc_result_t result = pqc_sign_keypair(server->dilithium_pk, server->dilithium_sk, PQC_DILITHIUM_3);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate signing key pair: %s\n", pqc_error_string(result));
        return result;
    }
    
    printf("✓ OTA Server %s initialized with Dilithium-3 signing keys\n", server->server_id);
    print_hex_truncated("Public key", server->dilithium_pk, PQC_DILITHIUM_3_PUBLIC_KEY_SIZE, 16);
    
    return PQC_SUCCESS;
}

/**
 * @brief Add firmware version to server
 */
pqc_result_t add_firmware_version(ota_server_t *server, uint32_t version, size_t size) {
    if (!server) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    // Reallocate firmware array
    server->firmware_versions = realloc(server->firmware_versions, 
                                       (server->firmware_count + 1) * sizeof(firmware_image_t));
    if (!server->firmware_versions) {
        return PQC_ERROR_MEMORY_ALLOCATION;
    }
    
    firmware_image_t *firmware = &server->firmware_versions[server->firmware_count];
    
    // Create firmware image
    pqc_result_t result = create_firmware_image(firmware, version, size);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    // Sign firmware image
    result = sign_firmware_image(firmware, server->dilithium_sk);
    if (result != PQC_SUCCESS) {
        free_firmware_image(firmware);
        return result;
    }
    
    server->firmware_count++;
    printf("✓ Added firmware v%u to server\n", version);
    
    return PQC_SUCCESS;
}

/**
 * @brief Get latest firmware version
 */
const firmware_image_t* get_latest_firmware(const ota_server_t *server) {
    if (!server || server->firmware_count == 0) {
        return NULL;
    }
    
    const firmware_image_t *latest = &server->firmware_versions[0];
    for (size_t i = 1; i < server->firmware_count; i++) {
        if (server->firmware_versions[i].version > latest->version) {
            latest = &server->firmware_versions[i];
        }
    }
    
    return latest;
}

/* ============================================================================
 * IOT DEVICE FUNCTIONS
 * ========================================================================== */

/**
 * @brief Initialize IoT device
 */
pqc_result_t init_iot_device(iot_device_t *device, const char *device_id, uint32_t current_version) {
    if (!device || !device_id) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    strncpy(device->device_id, device_id, sizeof(device->device_id) - 1);
    device->device_id[sizeof(device->device_id) - 1] = '\0';
    device->current_version = current_version;
    device->update_available = false;
    device->pending_update.data = NULL;
    
    printf("✓ IoT Device %s initialized (current firmware: v%u)\n", device_id, current_version);
    
    return PQC_SUCCESS;
}

/**
 * @brief Set device's trusted public key
 */
void set_device_trusted_key(iot_device_t *device, const uint8_t *trusted_pk) {
    if (device && trusted_pk) {
        memcpy(device->dilithium_pk, trusted_pk, PQC_DILITHIUM_3_PUBLIC_KEY_SIZE);
        printf("✓ Device %s configured with trusted public key\n", device->device_id);
    }
}

/**
 * @brief Check for firmware updates
 */
pqc_result_t check_for_updates(iot_device_t *device, const ota_server_t *server) {
    if (!device || !server) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    printf("\n--- Checking for Updates ---\n");
    printf("Device %s checking for updates (current: v%u)\n", device->device_id, device->current_version);
    
    const firmware_image_t *latest = get_latest_firmware(server);
    if (!latest) {
        printf("No firmware versions available on server\n");
        return PQC_SUCCESS;
    }
    
    printf("Latest firmware on server: v%u\n", latest->version);
    
    if (latest->version > device->current_version) {
        printf("✓ Update available: v%u -> v%u\n", device->current_version, latest->version);
        
        // Copy firmware to pending update
        device->pending_update = *latest;
        device->pending_update.data = malloc(latest->size);
        if (!device->pending_update.data) {
            return PQC_ERROR_MEMORY_ALLOCATION;
        }
        memcpy(device->pending_update.data, latest->data, latest->size);
        
        device->update_available = true;
    } else {
        printf("Device is up to date\n");
        device->update_available = false;
    }
    
    return PQC_SUCCESS;
}

/**
 * @brief Install firmware update
 */
pqc_result_t install_firmware_update(iot_device_t *device) {
    if (!device || !device->update_available) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    printf("\n--- Installing Firmware Update ---\n");
    printf("Device %s installing firmware v%u\n", device->device_id, device->pending_update.version);
    
    // Verify firmware signature
    pqc_result_t result = verify_firmware_image(&device->pending_update, device->dilithium_pk);
    if (result != PQC_SUCCESS) {
        printf("❌ Firmware signature verification failed: %s\n", pqc_error_string(result));
        return result;
    }
    
    // Verify checksum
    uint32_t calculated_checksum = calculate_checksum(device->pending_update.data, 
                                                     device->pending_update.size);
    if (calculated_checksum != device->pending_update.checksum) {
        printf("❌ Firmware checksum verification failed\n");
        printf("  Expected: 0x%08X\n", device->pending_update.checksum);
        printf("  Calculated: 0x%08X\n", calculated_checksum);
        return PQC_ERROR_VERIFICATION_FAILED;
    }
    
    printf("✓ Firmware integrity verified\n");
    
    // Simulate firmware installation
    printf("Installing firmware...\n");
    for (int i = 0; i < 10; i++) {
        printf("  Progress: %d%%\r", (i + 1) * 10);
        fflush(stdout);
        usleep(100000); // 100ms delay
    }
    printf("\n");
    
    // Update device version
    device->current_version = device->pending_update.version;
    device->update_available = false;
    
    // Cleanup pending update
    free_firmware_image(&device->pending_update);
    
    printf("✓ Firmware v%u installed successfully\n", device->current_version);
    
    return PQC_SUCCESS;
}

/* ============================================================================
 * MAIN FUNCTION
 * ========================================================================== */

int main(void) {
    printf("=== OTA Firmware Update with Quantum-Resistant Signatures ===\n");
    printf("Demonstrating secure firmware updates using Dilithium signatures\n\n");
    
    // Initialize PQC library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize PQC library: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Initialize OTA server
    ota_server_t server;
    result = init_ota_server(&server, "ota.example.com");
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize OTA server: %s\n", pqc_error_string(result));
        pqc_cleanup();
        return 1;
    }
    
    // Add firmware versions to server
    printf("\n--- Adding Firmware Versions ---\n");
    result = add_firmware_version(&server, 1, 1024 * 1024);  // 1MB firmware
    if (result != PQC_SUCCESS) {
        printf("Failed to add firmware v1: %s\n", pqc_error_string(result));
        pqc_cleanup();
        return 1;
    }
    
    result = add_firmware_version(&server, 2, 1024 * 1024);  // 1MB firmware
    if (result != PQC_SUCCESS) {
        printf("Failed to add firmware v2: %s\n", pqc_error_string(result));
        pqc_cleanup();
        return 1;
    }
    
    result = add_firmware_version(&server, 3, 1024 * 1024);  // 1MB firmware
    if (result != PQC_SUCCESS) {
        printf("Failed to add firmware v3: %s\n", pqc_error_string(result));
        pqc_cleanup();
        return 1;
    }
    
    // Initialize IoT devices
    iot_device_t devices[3];
    const char *device_names[] = {"device-001", "device-002", "device-003"};
    uint32_t device_versions[] = {1, 2, 1};
    
    printf("\n--- Initializing IoT Devices ---\n");
    for (int i = 0; i < 3; i++) {
        result = init_iot_device(&devices[i], device_names[i], device_versions[i]);
        if (result != PQC_SUCCESS) {
            printf("Failed to initialize device %s: %s\n", device_names[i], pqc_error_string(result));
            pqc_cleanup();
            return 1;
        }
        
        // Set trusted public key
        set_device_trusted_key(&devices[i], server.dilithium_pk);
    }
    
    // Check for updates and install them
    for (int i = 0; i < 3; i++) {
        result = check_for_updates(&devices[i], &server);
        if (result != PQC_SUCCESS) {
            printf("Failed to check for updates on %s: %s\n", devices[i].device_id, pqc_error_string(result));
            pqc_cleanup();
            return 1;
        }
        
        if (devices[i].update_available) {
            result = install_firmware_update(&devices[i]);
            if (result != PQC_SUCCESS) {
                printf("Failed to install update on %s: %s\n", devices[i].device_id, pqc_error_string(result));
                pqc_cleanup();
                return 1;
            }
        }
    }
    
    // Cleanup
    for (size_t i = 0; i < server.firmware_count; i++) {
        free_firmware_image(&server.firmware_versions[i]);
    }
    free(server.firmware_versions);
    
    for (int i = 0; i < 3; i++) {
        free_firmware_image(&devices[i].pending_update);
    }
    
    pqc_cleanup();
    
    printf("\n=== Example Completed Successfully ===\n");
    printf("✓ OTA server created with multiple signed firmware versions\n");
    printf("✓ IoT devices verified firmware signatures using Dilithium-3\n");
    printf("✓ Secure firmware updates demonstrated with quantum-resistant signatures\n");
    
    return 0;
}
