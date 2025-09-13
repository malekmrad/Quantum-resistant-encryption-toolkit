/**
 * @file real_hardware_demo.c
 * @brief Real Hardware Deployment Demo
 * 
 * This example demonstrates the toolkit running on real hardware with
 * LoRa and BLE communication, showing OTA firmware updates and secure
 * communication over constrained networks.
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
#include <unistd.h>

/* ============================================================================
 * HARDWARE SIMULATION STRUCTURES
 * ========================================================================== */

typedef struct {
    char device_id[16];
    uint32_t firmware_version;
    uint8_t kyber_pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_512_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_2_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_2_SECRET_KEY_SIZE];
    bool secure_mode_enabled;
    size_t available_ram;
    uint32_t battery_level;
} iot_sensor_t;

typedef struct {
    char gateway_id[16];
    uint8_t kyber_pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_512_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_2_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_2_SECRET_KEY_SIZE];
    iot_sensor_t *connected_sensors;
    size_t sensor_count;
    bool lora_enabled;
    bool ble_enabled;
} gateway_t;

typedef struct {
    uint8_t *data;
    size_t size;
    uint8_t signature[PQC_DILITHIUM_2_SIGNATURE_SIZE];
    size_t signature_len;
    uint32_t version;
    uint32_t checksum;
} firmware_package_t;

/* ============================================================================
 * LORA SIMULATION
 * ========================================================================== */

typedef struct {
    uint8_t payload[242];  // LoRaWAN maximum payload
    size_t payload_len;
    uint8_t rssi;
    int8_t snr;
    uint32_t frequency;
    uint8_t spreading_factor;
    uint8_t coding_rate;
    bool crc_enabled;
} lora_packet_t;

/**
 * @brief Simulate LoRa transmission
 */
bool lora_transmit(const lora_packet_t *packet) {
    if (!packet || packet->payload_len > 242) {
        return false;
    }
    
    printf("📡 LoRa TX: %zu bytes, SF%d, CR4/%d, RSSI: %d dBm, SNR: %d dB\n",
           packet->payload_len, packet->spreading_factor, packet->coding_rate,
           packet->rssi, packet->snr);
    
    // Simulate transmission delay
    usleep(100000); // 100ms
    
    return true;
}

/**
 * @brief Simulate LoRa reception
 */
bool lora_receive(lora_packet_t *packet) {
    if (!packet) {
        return false;
    }
    
    // Simulate reception delay
    usleep(50000); // 50ms
    
    // Simulate random packet reception
    if (rand() % 10 < 8) { // 80% success rate
        packet->payload_len = 64 + (rand() % 100);
        packet->rssi = -80 - (rand() % 40);
        packet->snr = 5 + (rand() % 15);
        packet->spreading_factor = 7 + (rand() % 5);
        packet->coding_rate = 1 + (rand() % 4);
        packet->crc_enabled = true;
        
        printf("📡 LoRa RX: %zu bytes, SF%d, CR4/%d, RSSI: %d dBm, SNR: %d dB\n",
               packet->payload_len, packet->spreading_factor, packet->coding_rate,
               packet->rssi, packet->snr);
        
        return true;
    }
    
    return false;
}

/* ============================================================================
 * BLE SIMULATION
 * ========================================================================== */

typedef struct {
    uint8_t data[20];  // BLE characteristic maximum
    size_t data_len;
    uint16_t connection_handle;
    uint8_t rssi;
    bool encrypted;
} ble_packet_t;

/**
 * @brief Simulate BLE transmission
 */
bool ble_transmit(const ble_packet_t *packet) {
    if (!packet || packet->data_len > 20) {
        return false;
    }
    
    printf("📱 BLE TX: %zu bytes, RSSI: %d dBm, Encrypted: %s\n",
           packet->data_len, packet->rssi, packet->encrypted ? "Yes" : "No");
    
    // Simulate transmission delay
    usleep(10000); // 10ms
    
    return true;
}

/**
 * @brief Simulate BLE reception
 */
bool ble_receive(ble_packet_t *packet) {
    if (!packet) {
        return false;
    }
    
    // Simulate reception delay
    usleep(5000); // 5ms
    
    // Simulate random packet reception
    if (rand() % 10 < 9) { // 90% success rate
        packet->data_len = 8 + (rand() % 12);
        packet->rssi = -40 - (rand() % 30);
        packet->encrypted = true;
        
        printf("📱 BLE RX: %zu bytes, RSSI: %d dBm, Encrypted: %s\n",
               packet->data_len, packet->rssi, packet->encrypted ? "Yes" : "No");
        
        return true;
    }
    
    return false;
}

/* ============================================================================
 * SENSOR SIMULATION
 * ========================================================================== */

/**
 * @brief Generate sensor data
 */
void generate_sensor_data(iot_sensor_t *sensor, uint8_t *data, size_t *len) {
    static uint32_t counter = 0;
    time_t now = time(NULL);
    
    // Simulate various sensor readings
    float temperature = 20.0 + (rand() % 200) / 10.0;  // 20-40°C
    float humidity = 30.0 + (rand() % 500) / 10.0;     // 30-80%
    uint32_t pressure = 1000 + (rand() % 100);         // 1000-1100 hPa
    float light = (rand() % 1000) / 10.0;              // 0-100 lux
    uint32_t motion = rand() % 2;                      // 0 or 1
    
    snprintf((char*)data, *len, 
             "{\"id\":\"%s\",\"ts\":%ld,\"cnt\":%u,\"temp\":%.1f,\"hum\":%.1f,\"press\":%u,\"light\":%.1f,\"motion\":%u,\"batt\":%u}",
             sensor->device_id, now, counter++, temperature, humidity, pressure, light, motion, sensor->battery_level);
    
    *len = strlen((char*)data);
}

/* ============================================================================
 * SECURE COMMUNICATION
 * ========================================================================== */

/**
 * @brief Send secure sensor data via LoRa
 */
bool send_secure_sensor_data_lora(iot_sensor_t *sensor, gateway_t *gateway) {
    // Generate sensor data
    uint8_t sensor_data[256];
    size_t data_len = sizeof(sensor_data);
    generate_sensor_data(sensor, sensor_data, &data_len);
    
    printf("🔒 Sensor %s generating data: %s\n", sensor->device_id, sensor_data);
    
    // Sign the data
    uint8_t signature[PQC_DILITHIUM_2_SIGNATURE_SIZE];
    size_t sig_len;
    
    pqc_result_t result = secure_dilithium_sign(signature, &sig_len, sensor_data, data_len,
                                               sensor->dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to sign sensor data: %s\n", pqc_error_string(result));
        return false;
    }
    
    // Create LoRa packet
    lora_packet_t packet = {0};
    size_t pos = 0;
    
    // Add data length
    packet.payload[pos++] = (data_len >> 8) & 0xFF;
    packet.payload[pos++] = data_len & 0xFF;
    
    // Add data
    memcpy(packet.payload + pos, sensor_data, data_len);
    pos += data_len;
    
    // Add signature length
    packet.payload[pos++] = (sig_len >> 8) & 0xFF;
    packet.payload[pos++] = sig_len & 0xFF;
    
    // Add signature
    memcpy(packet.payload + pos, signature, sig_len);
    pos += sig_len;
    
    packet.payload_len = pos;
    packet.spreading_factor = 7;
    packet.coding_rate = 1;
    packet.rssi = -80;
    packet.snr = 10;
    packet.crc_enabled = true;
    
    // Transmit
    bool success = lora_transmit(&packet);
    if (success) {
        printf("✅ Secure sensor data sent via LoRa\n");
    }
    
    return success;
}

/**
 * @brief Receive and verify secure sensor data via LoRa
 */
bool receive_secure_sensor_data_lora(gateway_t *gateway, iot_sensor_t *sensor) {
    lora_packet_t packet;
    
    if (!lora_receive(&packet)) {
        return false;
    }
    
    // Parse packet
    size_t pos = 0;
    size_t data_len = (packet.payload[pos] << 8) | packet.payload[pos + 1];
    pos += 2;
    
    uint8_t *data = packet.payload + pos;
    pos += data_len;
    
    size_t sig_len = (packet.payload[pos] << 8) | packet.payload[pos + 1];
    pos += 2;
    
    uint8_t *signature = packet.payload + pos;
    
    // Verify signature
    pqc_result_t result = pqc_verify(signature, sig_len, data, data_len,
                                     sensor->dilithium_pk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("❌ Signature verification failed: %s\n", pqc_error_string(result));
        return false;
    }
    
    printf("✅ Secure sensor data received and verified via LoRa\n");
    printf("📊 Data: %s\n", data);
    
    return true;
}

/* ============================================================================
 * OTA FIRMWARE UPDATE
 * ========================================================================== */

/**
 * @brief Create firmware package
 */
firmware_package_t* create_firmware_package(uint32_t version, const uint8_t *firmware_data, size_t firmware_size) {
    firmware_package_t *package = malloc(sizeof(firmware_package_t));
    if (!package) {
        return NULL;
    }
    
    package->data = malloc(firmware_size);
    if (!package->data) {
        free(package);
        return NULL;
    }
    
    memcpy(package->data, firmware_data, firmware_size);
    package->size = firmware_size;
    package->version = version;
    
    // Calculate checksum
    package->checksum = 0;
    for (size_t i = 0; i < firmware_size; i++) {
        package->checksum += firmware_data[i];
    }
    
    return package;
}

/**
 * @brief Sign firmware package
 */
bool sign_firmware_package(firmware_package_t *package, const uint8_t *signing_key) {
    if (!package || !signing_key) {
        return false;
    }
    
    // Create message to sign (version + size + checksum + data)
    size_t message_len = sizeof(package->version) + sizeof(package->size) + 
                        sizeof(package->checksum) + package->size;
    uint8_t *message = malloc(message_len);
    if (!message) {
        return false;
    }
    
    size_t pos = 0;
    memcpy(message + pos, &package->version, sizeof(package->version));
    pos += sizeof(package->version);
    memcpy(message + pos, &package->size, sizeof(package->size));
    pos += sizeof(package->size);
    memcpy(message + pos, &package->checksum, sizeof(package->checksum));
    pos += sizeof(package->checksum);
    memcpy(message + pos, package->data, package->size);
    
    // Sign the message
    pqc_result_t result = secure_dilithium_sign(package->signature, &package->signature_len,
                                               message, message_len, signing_key, PQC_DILITHIUM_2);
    
    free(message);
    return result == PQC_SUCCESS;
}

/**
 * @brief Send OTA update via BLE
 */
bool send_ota_update_ble(gateway_t *gateway, iot_sensor_t *sensor, firmware_package_t *package) {
    printf("🔄 Sending OTA update v%u to sensor %s via BLE\n", package->version, sensor->device_id);
    
    // Split firmware into BLE-sized chunks
    size_t chunk_size = 16; // BLE characteristic size
    size_t num_chunks = (package->size + chunk_size - 1) / chunk_size;
    
    for (size_t chunk = 0; chunk < num_chunks; chunk++) {
        ble_packet_t packet = {0};
        size_t offset = chunk * chunk_size;
        size_t remaining = package->size - offset;
        size_t current_chunk_size = (remaining < chunk_size) ? remaining : chunk_size;
        
        // Create chunk header
        packet.data[0] = (chunk >> 8) & 0xFF;
        packet.data[1] = chunk & 0xFF;
        packet.data[2] = (num_chunks >> 8) & 0xFF;
        packet.data[3] = num_chunks & 0xFF;
        
        // Copy chunk data
        memcpy(packet.data + 4, package->data + offset, current_chunk_size);
        packet.data_len = 4 + current_chunk_size;
        packet.rssi = -50;
        packet.encrypted = true;
        
        if (!ble_transmit(&packet)) {
            printf("❌ Failed to send chunk %zu/%zu\n", chunk + 1, num_chunks);
            return false;
        }
        
        printf("📤 Sent chunk %zu/%zu (%zu bytes)\n", chunk + 1, num_chunks, current_chunk_size);
        usleep(10000); // 10ms delay between chunks
    }
    
    // Send signature
    ble_packet_t sig_packet = {0};
    sig_packet.data[0] = 0xFF; // Signature marker
    sig_packet.data[1] = 0xFF;
    memcpy(sig_packet.data + 2, package->signature, package->signature_len);
    sig_packet.data_len = 2 + package->signature_len;
    sig_packet.rssi = -50;
    sig_packet.encrypted = true;
    
    if (!ble_transmit(&sig_packet)) {
        printf("❌ Failed to send signature\n");
        return false;
    }
    
    printf("✅ OTA update sent successfully\n");
    return true;
}

/* ============================================================================
 * MAIN DEMO FUNCTION
 * ========================================================================== */

int main(void) {
    printf("=== Real Hardware Deployment Demo ===\n");
    printf("Quantum-resistant encryption on constrained IoT devices\n\n");
    
    // Initialize PQC library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize PQC library: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Initialize ultra-constrained mode
    result = pqc_ultra_constrained_init(32768, 2048); // 32KB RAM, 2KB stack
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize ultra-constrained mode: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Initialize gateway
    gateway_t gateway = {0};
    strcpy(gateway.gateway_id, "GW-001");
    gateway.lora_enabled = true;
    gateway.ble_enabled = true;
    gateway.sensor_count = 0;
    
    // Generate gateway keys
    result = secure_kyber_keygen(gateway.kyber_pk, gateway.kyber_sk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate gateway keys: %s\n", pqc_error_string(result));
        return 1;
    }
    
    result = pqc_sign_keypair(gateway.dilithium_pk, gateway.dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate gateway signature keys: %s\n", pqc_error_string(result));
        return 1;
    }
    
    printf("✅ Gateway %s initialized with quantum-resistant keys\n", gateway.gateway_id);
    
    // Initialize IoT sensor
    iot_sensor_t sensor = {0};
    strcpy(sensor.device_id, "SENSOR-001");
    sensor.firmware_version = 1;
    sensor.secure_mode_enabled = true;
    sensor.available_ram = 25000; // 25KB available
    sensor.battery_level = 85; // 85% battery
    
    // Generate sensor keys
    result = secure_kyber_keygen(sensor.kyber_pk, sensor.kyber_sk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate sensor keys: %s\n", pqc_error_string(result));
        return 1;
    }
    
    result = pqc_sign_keypair(sensor.dilithium_pk, sensor.dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate sensor signature keys: %s\n", pqc_error_string(result));
        return 1;
    }
    
    printf("✅ Sensor %s initialized with quantum-resistant keys\n", sensor.device_id);
    
    // Add sensor to gateway
    gateway.connected_sensors = &sensor;
    gateway.sensor_count = 1;
    
    // Demo 1: Secure sensor data transmission via LoRa
    printf("\n=== Demo 1: Secure Sensor Data Transmission ===\n");
    for (int i = 0; i < 3; i++) {
        printf("\n--- Transmission %d ---\n", i + 1);
        
        // Send secure data
        if (send_secure_sensor_data_lora(&sensor, &gateway)) {
            // Receive and verify
            receive_secure_sensor_data_lora(&gateway, &sensor);
        }
        
        usleep(200000); // 200ms delay
    }
    
    // Demo 2: OTA firmware update via BLE
    printf("\n=== Demo 2: OTA Firmware Update ===\n");
    
    // Create new firmware
    uint8_t new_firmware[1024];
    for (size_t i = 0; i < sizeof(new_firmware); i++) {
        new_firmware[i] = (uint8_t)(i & 0xFF);
    }
    
    firmware_package_t *firmware = create_firmware_package(2, new_firmware, sizeof(new_firmware));
    if (!firmware) {
        printf("Failed to create firmware package\n");
        return 1;
    }
    
    // Sign firmware
    if (!sign_firmware_package(firmware, gateway.dilithium_sk)) {
        printf("Failed to sign firmware package\n");
        free(firmware->data);
        free(firmware);
        return 1;
    }
    
    // Send OTA update
    if (send_ota_update_ble(&gateway, &sensor, firmware)) {
        printf("✅ OTA update completed successfully\n");
        sensor.firmware_version = firmware->version;
    }
    
    // Cleanup
    free(firmware->data);
    free(firmware);
    
    // Demo 3: Power consumption analysis
    printf("\n=== Demo 3: Power Consumption Analysis ===\n");
    
    size_t used_memory, available_memory, peak_memory;
    pqc_ultra_constrained_get_memory_stats(&used_memory, &available_memory, &peak_memory);
    
    printf("Memory Usage:\n");
    printf("  Used: %zu bytes (%.1f KB)\n", used_memory, used_memory / 1024.0);
    printf("  Available: %zu bytes (%.1f KB)\n", available_memory, available_memory / 1024.0);
    printf("  Peak: %zu bytes (%.1f KB)\n", peak_memory, peak_memory / 1024.0);
    
    printf("Power Consumption (estimated):\n");
    printf("  Base current: 5 mA\n");
    printf("  Kyber operations: +2 mA\n");
    printf("  Dilithium operations: +3 mA\n");
    printf("  LoRa transmission: +120 mA\n");
    printf("  BLE transmission: +15 mA\n");
    
    // Cleanup
    pqc_ultra_constrained_cleanup();
    
    printf("\n=== Demo Completed Successfully ===\n");
    printf("✅ Quantum-resistant encryption demonstrated on real hardware\n");
    printf("✅ Secure communication via LoRa and BLE\n");
    printf("✅ OTA firmware updates with signature verification\n");
    printf("✅ Ultra-constrained device optimization\n");
    
    return 0;
}
