/**
 * @file iot_mqtt.c
 * @brief IoT MQTT Secure Telemetry Example
 * 
 * This example demonstrates how to use the Quantum-Resistant Encryption Toolkit
 * for secure communication between IoT sensors and a server using MQTT.
 * It shows Kyber key exchange for establishing secure channels and Dilithium
 * signatures for message authentication.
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
#include <unistd.h>

/* ============================================================================
 * MQTT SIMULATION STRUCTURES
 * ========================================================================== */

typedef struct {
    char topic[256];
    uint8_t *payload;
    size_t payload_len;
    uint8_t qos;
    bool retain;
} mqtt_message_t;

typedef struct {
    char client_id[64];
    uint8_t kyber_pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_768_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_3_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_3_SECRET_KEY_SIZE];
    uint8_t shared_secret[PQC_KYBER_768_SHARED_SECRET_SIZE];
    bool key_exchange_done;
} iot_device_t;

typedef struct {
    char broker_id[64];
    uint8_t kyber_pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_768_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_3_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_3_SECRET_KEY_SIZE];
    iot_device_t *devices;
    size_t device_count;
} mqtt_broker_t;

/* ============================================================================
 * UTILITY FUNCTIONS
 * ========================================================================== */

/**
 * @brief Print hex data
 */
void print_hex(const char *label, const uint8_t *data, size_t len) {
    printf("%s: ", label);
    for (size_t i = 0; i < len; i++) {
        printf("%02x", data[i]);
    }
    printf("\n");
}

/**
 * @brief Generate sensor data
 */
void generate_sensor_data(uint8_t *data, size_t *len) {
    static uint32_t counter = 0;
    time_t now = time(NULL);
    
    // Simulate sensor readings
    float temperature = 20.0 + (rand() % 200) / 10.0;  // 20-40°C
    float humidity = 30.0 + (rand() % 500) / 10.0;     // 30-80%
    uint32_t pressure = 1000 + (rand() % 100);         // 1000-1100 hPa
    
    snprintf((char*)data, *len, 
             "{\"timestamp\":%ld,\"counter\":%u,\"temperature\":%.1f,\"humidity\":%.1f,\"pressure\":%u}",
             now, counter++, temperature, humidity, pressure);
    
    *len = strlen((char*)data);
}

/**
 * @brief Simulate network delay
 */
void network_delay(void) {
    usleep(10000 + (rand() % 50000)); // 10-60ms delay
}

/* ============================================================================
 * MQTT SIMULATION FUNCTIONS
 * ========================================================================== */

/**
 * @brief Initialize IoT device
 */
pqc_result_t init_iot_device(iot_device_t *device, const char *client_id) {
    if (!device || !client_id) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    strncpy(device->client_id, client_id, sizeof(device->client_id) - 1);
    device->client_id[sizeof(device->client_id) - 1] = '\0';
    device->key_exchange_done = false;
    
    // Generate Kyber key pair
    pqc_result_t result = pqc_kem_keypair(device->kyber_pk, device->kyber_sk, PQC_KYBER_768);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate Kyber key pair for device: %s\n", pqc_error_string(result));
        return result;
    }
    
    // Generate Dilithium key pair
    result = pqc_sign_keypair(device->dilithium_pk, device->dilithium_sk, PQC_DILITHIUM_3);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate Dilithium key pair for device: %s\n", pqc_error_string(result));
        return result;
    }
    
    printf("✓ Device %s initialized with PQC keys\n", device->client_id);
    return PQC_SUCCESS;
}

/**
 * @brief Initialize MQTT broker
 */
pqc_result_t init_mqtt_broker(mqtt_broker_t *broker, const char *broker_id) {
    if (!broker || !broker_id) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    strncpy(broker->broker_id, broker_id, sizeof(broker->broker_id) - 1);
    broker->broker_id[sizeof(broker->broker_id) - 1] = '\0';
    broker->devices = NULL;
    broker->device_count = 0;
    
    // Generate Kyber key pair
    pqc_result_t result = pqc_kem_keypair(broker->kyber_pk, broker->kyber_sk, PQC_KYBER_768);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate Kyber key pair for broker: %s\n", pqc_error_string(result));
        return result;
    }
    
    // Generate Dilithium key pair
    result = pqc_sign_keypair(broker->dilithium_pk, broker->dilithium_sk, PQC_DILITHIUM_3);
    if (result != PQC_SUCCESS) {
        printf("Failed to generate Dilithium key pair for broker: %s\n", pqc_error_string(result));
        return result;
    }
    
    printf("✓ MQTT Broker %s initialized with PQC keys\n", broker->broker_id);
    return PQC_SUCCESS;
}

/**
 * @brief Register device with broker
 */
pqc_result_t register_device(mqtt_broker_t *broker, iot_device_t *device) {
    if (!broker || !device) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    // Reallocate device array
    broker->devices = realloc(broker->devices, (broker->device_count + 1) * sizeof(iot_device_t));
    if (!broker->devices) {
        return PQC_ERROR_MEMORY_ALLOCATION;
    }
    
    // Copy device data
    memcpy(&broker->devices[broker->device_count], device, sizeof(iot_device_t));
    broker->device_count++;
    
    printf("✓ Device %s registered with broker %s\n", device->client_id, broker->broker_id);
    return PQC_SUCCESS;
}

/**
 * @brief Perform key exchange between device and broker
 */
pqc_result_t perform_key_exchange(mqtt_broker_t *broker, iot_device_t *device) {
    if (!broker || !device) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    printf("\n--- Performing Key Exchange ---\n");
    
    // Device sends its public key to broker
    printf("Device %s sending Kyber public key to broker...\n", device->client_id);
    network_delay();
    
    // Broker encapsulates shared secret using device's public key
    uint8_t ciphertext[PQC_KYBER_768_CIPHERTEXT_SIZE];
    uint8_t shared_secret[PQC_KYBER_768_SHARED_SECRET_SIZE];
    
    pqc_result_t result = pqc_kem_enc(ciphertext, shared_secret, device->kyber_pk, PQC_KYBER_768);
    if (result != PQC_SUCCESS) {
        printf("Broker failed to encapsulate shared secret: %s\n", pqc_error_string(result));
        return result;
    }
    
    printf("Broker encapsulated shared secret\n");
    network_delay();
    
    // Device decapsulates shared secret
    result = pqc_kem_dec(device->shared_secret, ciphertext, device->kyber_sk, PQC_KYBER_768);
    if (result != PQC_SUCCESS) {
        printf("Device failed to decapsulate shared secret: %s\n", pqc_error_string(result));
        return result;
    }
    
    // Verify shared secrets match
    if (memcmp(device->shared_secret, shared_secret, PQC_KYBER_768_SHARED_SECRET_SIZE) != 0) {
        printf("❌ Key exchange failed: shared secrets don't match\n");
        return PQC_ERROR_VERIFICATION_FAILED;
    }
    
    device->key_exchange_done = true;
    printf("✓ Key exchange completed successfully\n");
    print_hex("Shared secret", device->shared_secret, PQC_KYBER_768_SHARED_SECRET_SIZE);
    
    return PQC_SUCCESS;
}

/**
 * @brief Send secure telemetry message
 */
pqc_result_t send_secure_telemetry(mqtt_broker_t *broker, iot_device_t *device) {
    if (!broker || !device || !device->key_exchange_done) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    printf("\n--- Sending Secure Telemetry ---\n");
    
    // Generate sensor data
    uint8_t sensor_data[512];
    size_t data_len = sizeof(sensor_data);
    generate_sensor_data(sensor_data, &data_len);
    
    printf("Device %s generated sensor data: %s\n", device->client_id, sensor_data);
    
    // Sign the message
    uint8_t signature[PQC_DILITHIUM_3_SIGNATURE_SIZE];
    size_t sig_len;
    
    pqc_result_t result = pqc_sign(signature, &sig_len, sensor_data, data_len, 
                                   device->dilithium_sk, PQC_DILITHIUM_3);
    if (result != PQC_SUCCESS) {
        printf("Failed to sign message: %s\n", pqc_error_string(result));
        return result;
    }
    
    printf("Message signed with Dilithium-3\n");
    network_delay();
    
    // Simulate MQTT message
    mqtt_message_t mqtt_msg;
    snprintf(mqtt_msg.topic, sizeof(mqtt_msg.topic), "sensors/%s/telemetry", device->client_id);
    
    // Create signed message payload
    size_t payload_len = data_len + sig_len + 4; // +4 for length fields
    mqtt_msg.payload = malloc(payload_len);
    if (!mqtt_msg.payload) {
        return PQC_ERROR_MEMORY_ALLOCATION;
    }
    
    size_t pos = 0;
    // Add data length
    mqtt_msg.payload[pos++] = (data_len >> 8) & 0xFF;
    mqtt_msg.payload[pos++] = data_len & 0xFF;
    // Add data
    memcpy(mqtt_msg.payload + pos, sensor_data, data_len);
    pos += data_len;
    // Add signature length
    mqtt_msg.payload[pos++] = (sig_len >> 8) & 0xFF;
    mqtt_msg.payload[pos++] = sig_len & 0xFF;
    // Add signature
    memcpy(mqtt_msg.payload + pos, signature, sig_len);
    
    mqtt_msg.payload_len = payload_len;
    mqtt_msg.qos = 1;
    mqtt_msg.retain = false;
    
    printf("MQTT message sent to topic: %s\n", mqtt_msg.topic);
    printf("Payload size: %zu bytes\n", mqtt_msg.payload_len);
    network_delay();
    
    // Broker receives and verifies message
    printf("Broker %s received message from %s\n", broker->broker_id, device->client_id);
    
    // Extract data and signature
    pos = 0;
    size_t recv_data_len = (mqtt_msg.payload[pos] << 8) | mqtt_msg.payload[pos + 1];
    pos += 2;
    uint8_t *recv_data = mqtt_msg.payload + pos;
    pos += recv_data_len;
    size_t recv_sig_len = (mqtt_msg.payload[pos] << 8) | mqtt_msg.payload[pos + 1];
    pos += 2;
    uint8_t *recv_signature = mqtt_msg.payload + pos;
    
    // Verify signature
    result = pqc_verify(recv_signature, recv_sig_len, recv_data, recv_data_len,
                        device->dilithium_pk, PQC_DILITHIUM_3);
    if (result != PQC_SUCCESS) {
        printf("❌ Message verification failed: %s\n", pqc_error_string(result));
        free(mqtt_msg.payload);
        return result;
    }
    
    printf("✓ Message verified successfully\n");
    printf("Received sensor data: %s\n", recv_data);
    
    free(mqtt_msg.payload);
    return PQC_SUCCESS;
}

/* ============================================================================
 * MAIN FUNCTION
 * ========================================================================== */

int main(void) {
    printf("=== IoT MQTT Secure Telemetry Example ===\n");
    printf("Demonstrating quantum-resistant encryption for IoT devices\n\n");
    
    // Initialize PQC library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize PQC library: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Initialize broker
    mqtt_broker_t broker;
    result = init_mqtt_broker(&broker, "broker.example.com");
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize broker: %s\n", pqc_error_string(result));
        pqc_cleanup();
        return 1;
    }
    
    // Initialize IoT devices
    iot_device_t devices[3];
    const char *device_names[] = {"sensor-001", "sensor-002", "sensor-003"};
    
    for (int i = 0; i < 3; i++) {
        result = init_iot_device(&devices[i], device_names[i]);
        if (result != PQC_SUCCESS) {
            printf("Failed to initialize device %s: %s\n", device_names[i], pqc_error_string(result));
            pqc_cleanup();
            return 1;
        }
        
        // Register device with broker
        result = register_device(&broker, &devices[i]);
        if (result != PQC_SUCCESS) {
            printf("Failed to register device %s: %s\n", device_names[i], pqc_error_string(result));
            pqc_cleanup();
            return 1;
        }
    }
    
    // Perform key exchange for each device
    for (int i = 0; i < 3; i++) {
        result = perform_key_exchange(&broker, &devices[i]);
        if (result != PQC_SUCCESS) {
            printf("Key exchange failed for device %s: %s\n", devices[i].client_id, pqc_error_string(result));
            pqc_cleanup();
            return 1;
        }
    }
    
    // Send secure telemetry messages
    printf("\n=== Sending Telemetry Messages ===\n");
    for (int round = 0; round < 3; round++) {
        printf("\n--- Round %d ---\n", round + 1);
        
        for (int i = 0; i < 3; i++) {
            result = send_secure_telemetry(&broker, &devices[i]);
            if (result != PQC_SUCCESS) {
                printf("Failed to send telemetry from %s: %s\n", devices[i].client_id, pqc_error_string(result));
                pqc_cleanup();
                return 1;
            }
            
            // Small delay between messages
            usleep(100000); // 100ms
        }
    }
    
    // Cleanup
    free(broker.devices);
    pqc_cleanup();
    
    printf("\n=== Example Completed Successfully ===\n");
    printf("✓ All devices successfully exchanged keys using Kyber-768\n");
    printf("✓ All telemetry messages signed and verified using Dilithium-3\n");
    printf("✓ Quantum-resistant security demonstrated for IoT communication\n");
    
    return 0;
}
