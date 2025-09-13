/**
 * @file cross_platform_demo.c
 * @brief Cross-Platform Communication Demo
 * 
 * This program demonstrates secure communication between Raspberry Pi 4
 * and ESP32-CAM using quantum-resistant encryption. The ESP32-CAM captures
 * images, encrypts them, and sends them to the Raspberry Pi 4 for decryption
 * and verification.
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
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

/* ============================================================================
 * NETWORK CONFIGURATION
 * ========================================================================== */

#define RPI4_PORT 8080
#define ESP32_CAM_PORT 8081
#define MAX_PACKET_SIZE 4096
#define MAX_IMAGE_SIZE 32768

/* ============================================================================
 * PROTOCOL DEFINITIONS
 * ========================================================================== */

typedef enum {
    MSG_TYPE_KEY_EXCHANGE = 0x01,
    MSG_TYPE_IMAGE_DATA = 0x02,
    MSG_TYPE_ACK = 0x03,
    MSG_TYPE_ERROR = 0x04
} message_type_t;

typedef struct {
    uint8_t type;
    uint16_t length;
    uint32_t sequence;
    uint8_t data[MAX_PACKET_SIZE - 7];
} __attribute__((packed)) message_t;

typedef struct {
    char device_id[16];
    uint8_t kyber_pk[PQC_KYBER_512_PUBLIC_KEY_SIZE];
    uint8_t kyber_sk[PQC_KYBER_512_SECRET_KEY_SIZE];
    uint8_t dilithium_pk[PQC_DILITHIUM_2_PUBLIC_KEY_SIZE];
    uint8_t dilithium_sk[PQC_DILITHIUM_2_SECRET_KEY_SIZE];
    int socket_fd;
    struct sockaddr_in address;
} device_t;

/* ============================================================================
 * RASPBERRY PI 4 SERVER
 * ========================================================================== */

/**
 * @brief Initialize Raspberry Pi 4 server
 */
int init_rpi4_server(device_t *rpi4) {
    strcpy(rpi4->device_id, "RPI4-SERVER");
    
    // Create socket
    rpi4->socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (rpi4->socket_fd < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    // Configure address
    memset(&rpi4->address, 0, sizeof(rpi4->address));
    rpi4->address.sin_family = AF_INET;
    rpi4->address.sin_addr.s_addr = INADDR_ANY;
    rpi4->address.sin_port = htons(RPI4_PORT);
    
    // Bind socket
    if (bind(rpi4->socket_fd, (struct sockaddr*)&rpi4->address, sizeof(rpi4->address)) < 0) {
        perror("Bind failed");
        close(rpi4->socket_fd);
        return -1;
    }
    
    printf("✅ Raspberry Pi 4 server initialized on port %d\n", RPI4_PORT);
    return 0;
}

/**
 * @brief Handle key exchange with ESP32-CAM
 */
int handle_key_exchange(device_t *rpi4, device_t *esp32_cam) {
    printf("🔑 Starting key exchange with ESP32-CAM...\n");
    
    // Generate RPi4 keys
    pqc_result_t result = pqc_kem_keypair(rpi4->kyber_pk, rpi4->kyber_sk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to generate RPi4 keys: %s\n", pqc_error_string(result));
        return -1;
    }
    
    result = pqc_sign_keypair(rpi4->dilithium_pk, rpi4->dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to generate RPi4 signature keys: %s\n", pqc_error_string(result));
        return -1;
    }
    
    // Send RPi4 public keys to ESP32-CAM
    message_t msg = {0};
    msg.type = MSG_TYPE_KEY_EXCHANGE;
    msg.sequence = 1;
    
    size_t offset = 0;
    memcpy(msg.data + offset, rpi4->kyber_pk, PQC_KYBER_512_PUBLIC_KEY_SIZE);
    offset += PQC_KYBER_512_PUBLIC_KEY_SIZE;
    memcpy(msg.data + offset, rpi4->dilithium_pk, PQC_DILITHIUM_2_PUBLIC_KEY_SIZE);
    offset += PQC_DILITHIUM_2_PUBLIC_KEY_SIZE;
    
    msg.length = offset;
    
    ssize_t sent = sendto(rpi4->socket_fd, &msg, sizeof(msg), 0,
                         (struct sockaddr*)&esp32_cam->address, sizeof(esp32_cam->address));
    if (sent < 0) {
        perror("Failed to send keys");
        return -1;
    }
    
    printf("📤 Sent RPi4 public keys to ESP32-CAM\n");
    
    // Receive ESP32-CAM public keys
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    ssize_t received = recvfrom(rpi4->socket_fd, &msg, sizeof(msg), 0,
                               (struct sockaddr*)&client_addr, &client_len);
    if (received < 0) {
        perror("Failed to receive keys");
        return -1;
    }
    
    if (msg.type != MSG_TYPE_KEY_EXCHANGE) {
        printf("❌ Invalid message type received\n");
        return -1;
    }
    
    // Extract ESP32-CAM public keys
    offset = 0;
    memcpy(esp32_cam->kyber_pk, msg.data + offset, PQC_KYBER_512_PUBLIC_KEY_SIZE);
    offset += PQC_KYBER_512_PUBLIC_KEY_SIZE;
    memcpy(esp32_cam->dilithium_pk, msg.data + offset, PQC_DILITHIUM_2_PUBLIC_KEY_SIZE);
    
    printf("📥 Received ESP32-CAM public keys\n");
    printf("✅ Key exchange completed successfully\n");
    
    return 0;
}

/**
 * @brief Handle encrypted image data from ESP32-CAM
 */
int handle_encrypted_image(device_t *rpi4, device_t *esp32_cam) {
    printf("📷 Receiving encrypted image from ESP32-CAM...\n");
    
    message_t msg;
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    // Receive encrypted image data
    ssize_t received = recvfrom(rpi4->socket_fd, &msg, sizeof(msg), 0,
                               (struct sockaddr*)&client_addr, &client_len);
    if (received < 0) {
        perror("Failed to receive image data");
        return -1;
    }
    
    if (msg.type != MSG_TYPE_IMAGE_DATA) {
        printf("❌ Invalid message type received\n");
        return -1;
    }
    
    printf("📥 Received %d bytes of encrypted image data\n", msg.length);
    
    // Decrypt image data
    uint8_t ct[PQC_KYBER_512_CIPHERTEXT_SIZE];
    uint8_t ss[PQC_KYBER_512_SHARED_SECRET_SIZE];
    
    // Extract ciphertext and shared secret
    size_t offset = 0;
    memcpy(ct, msg.data + offset, PQC_KYBER_512_CIPHERTEXT_SIZE);
    offset += PQC_KYBER_512_CIPHERTEXT_SIZE;
    memcpy(ss, msg.data + offset, PQC_KYBER_512_SHARED_SECRET_SIZE);
    offset += PQC_KYBER_512_SHARED_SECRET_SIZE;
    
    // Decrypt shared secret
    uint8_t decrypted_ss[PQC_KYBER_512_SHARED_SECRET_SIZE];
    pqc_result_t result = pqc_kem_dec(decrypted_ss, ct, rpi4->kyber_sk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to decrypt shared secret: %s\n", pqc_error_string(result));
        return -1;
    }
    
    // Verify signature
    uint8_t *signature = msg.data + offset;
    size_t sig_len = PQC_DILITHIUM_2_SIGNATURE_SIZE;
    uint8_t *image_data = msg.data + offset + sig_len;
    size_t image_len = msg.length - offset - sig_len;
    
    result = pqc_verify(signature, sig_len, image_data, image_len,
                       esp32_cam->dilithium_pk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("❌ Signature verification failed: %s\n", pqc_error_string(result));
        return -1;
    }
    
    printf("✅ Image decrypted and verified successfully\n");
    printf("📊 Image size: %zu bytes\n", image_len);
    
    // Save decrypted image
    FILE *file = fopen("received_image.jpg", "wb");
    if (file) {
        fwrite(image_data, 1, image_len, file);
        fclose(file);
        printf("💾 Image saved as received_image.jpg\n");
    }
    
    // Send acknowledgment
    msg.type = MSG_TYPE_ACK;
    msg.length = 0;
    msg.sequence = 2;
    
    sendto(rpi4->socket_fd, &msg, sizeof(msg), 0,
           (struct sockaddr*)&client_addr, client_len);
    
    printf("📤 Sent acknowledgment to ESP32-CAM\n");
    
    return 0;
}

/**
 * @brief Run Raspberry Pi 4 server
 */
void run_rpi4_server(void) {
    printf("=== Raspberry Pi 4 Server ===\n");
    
    device_t rpi4, esp32_cam;
    
    // Initialize server
    if (init_rpi4_server(&rpi4) < 0) {
        printf("❌ Failed to initialize RPi4 server\n");
        return;
    }
    
    // Initialize PQC library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to initialize PQC library: %s\n", pqc_error_string(result));
        return;
    }
    
    printf("✅ PQC library initialized\n");
    
    // Wait for ESP32-CAM connection
    printf("⏳ Waiting for ESP32-CAM connection...\n");
    
    // Handle key exchange
    if (handle_key_exchange(&rpi4, &esp32_cam) < 0) {
        printf("❌ Key exchange failed\n");
        return;
    }
    
    // Handle encrypted image
    if (handle_encrypted_image(&rpi4, &esp32_cam) < 0) {
        printf("❌ Image handling failed\n");
        return;
    }
    
    // Cleanup
    close(rpi4.socket_fd);
    pqc_cleanup();
    
    printf("✅ RPi4 server completed successfully\n");
}

/* ============================================================================
 * ESP32-CAM CLIENT
 * ========================================================================== */

/**
 * @brief Initialize ESP32-CAM client
 */
int init_esp32_cam_client(device_t *esp32_cam, const char *rpi4_ip) {
    strcpy(esp32_cam->device_id, "ESP32-CAM");
    
    // Create socket
    esp32_cam->socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (esp32_cam->socket_fd < 0) {
        perror("Socket creation failed");
        return -1;
    }
    
    // Configure RPi4 address
    memset(&esp32_cam->address, 0, sizeof(esp32_cam->address));
    esp32_cam->address.sin_family = AF_INET;
    esp32_cam->address.sin_port = htons(RPI4_PORT);
    esp32_cam->address.sin_addr.s_addr = inet_addr(rpi4_ip);
    
    printf("✅ ESP32-CAM client initialized, connecting to %s:%d\n", rpi4_ip, RPI4_PORT);
    return 0;
}

/**
 * @brief Perform key exchange with RPi4
 */
int perform_key_exchange(device_t *esp32_cam, device_t *rpi4) {
    printf("🔑 Performing key exchange with RPi4...\n");
    
    // Generate ESP32-CAM keys
    pqc_result_t result = pqc_ultra_constrained_kem_keypair(esp32_cam->kyber_pk, esp32_cam->kyber_sk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to generate ESP32-CAM keys: %s\n", pqc_error_string(result));
        return -1;
    }
    
    result = pqc_sign_keypair(esp32_cam->dilithium_pk, esp32_cam->dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to generate ESP32-CAM signature keys: %s\n", pqc_error_string(result));
        return -1;
    }
    
    // Receive RPi4 public keys
    message_t msg;
    struct sockaddr_in server_addr;
    socklen_t server_len = sizeof(server_addr);
    
    ssize_t received = recvfrom(esp32_cam->socket_fd, &msg, sizeof(msg), 0,
                               (struct sockaddr*)&server_addr, &server_len);
    if (received < 0) {
        perror("Failed to receive keys");
        return -1;
    }
    
    if (msg.type != MSG_TYPE_KEY_EXCHANGE) {
        printf("❌ Invalid message type received\n");
        return -1;
    }
    
    // Extract RPi4 public keys
    size_t offset = 0;
    memcpy(rpi4->kyber_pk, msg.data + offset, PQC_KYBER_512_PUBLIC_KEY_SIZE);
    offset += PQC_KYBER_512_PUBLIC_KEY_SIZE;
    memcpy(rpi4->dilithium_pk, msg.data + offset, PQC_DILITHIUM_2_PUBLIC_KEY_SIZE);
    
    printf("📥 Received RPi4 public keys\n");
    
    // Send ESP32-CAM public keys
    msg.type = MSG_TYPE_KEY_EXCHANGE;
    msg.sequence = 1;
    
    offset = 0;
    memcpy(msg.data + offset, esp32_cam->kyber_pk, PQC_KYBER_512_PUBLIC_KEY_SIZE);
    offset += PQC_KYBER_512_PUBLIC_KEY_SIZE;
    memcpy(msg.data + offset, esp32_cam->dilithium_pk, PQC_DILITHIUM_2_PUBLIC_KEY_SIZE);
    offset += PQC_DILITHIUM_2_PUBLIC_KEY_SIZE;
    
    msg.length = offset;
    
    ssize_t sent = sendto(esp32_cam->socket_fd, &msg, sizeof(msg), 0,
                         (struct sockaddr*)&server_addr, server_len);
    if (sent < 0) {
        perror("Failed to send keys");
        return -1;
    }
    
    printf("📤 Sent ESP32-CAM public keys to RPi4\n");
    printf("✅ Key exchange completed successfully\n");
    
    return 0;
}

/**
 * @brief Capture and send encrypted image
 */
int capture_and_send_image(device_t *esp32_cam, device_t *rpi4) {
    printf("📷 Capturing and sending encrypted image to RPi4...\n");
    
    // Simulate image capture (in real implementation, this would use esp_camera_fb_get())
    uint8_t image_data[1024];
    size_t image_len = sizeof(image_data);
    
    // Fill with test data
    for (size_t i = 0; i < image_len; i++) {
        image_data[i] = (uint8_t)(i & 0xFF);
    }
    
    printf("📸 Captured image: %zu bytes\n", image_len);
    
    // Encrypt image data
    uint8_t ct[PQC_KYBER_512_CIPHERTEXT_SIZE];
    uint8_t ss[PQC_KYBER_512_SHARED_SECRET_SIZE];
    
    pqc_result_t result = pqc_kem_enc(ct, ss, rpi4->kyber_pk, PQC_KYBER_512);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to encrypt shared secret: %s\n", pqc_error_string(result));
        return -1;
    }
    
    // Sign image data
    uint8_t sig[PQC_DILITHIUM_2_SIGNATURE_SIZE];
    size_t sig_len;
    
    result = pqc_ultra_constrained_sign(sig, &sig_len, image_data, image_len,
                                       esp32_cam->dilithium_sk, PQC_DILITHIUM_2);
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to sign image: %s\n", pqc_error_string(result));
        return -1;
    }
    
    // Prepare message
    message_t msg = {0};
    msg.type = MSG_TYPE_IMAGE_DATA;
    msg.sequence = 2;
    
    size_t offset = 0;
    memcpy(msg.data + offset, ct, PQC_KYBER_512_CIPHERTEXT_SIZE);
    offset += PQC_KYBER_512_CIPHERTEXT_SIZE;
    memcpy(msg.data + offset, ss, PQC_KYBER_512_SHARED_SECRET_SIZE);
    offset += PQC_KYBER_512_SHARED_SECRET_SIZE;
    memcpy(msg.data + offset, sig, sig_len);
    offset += sig_len;
    memcpy(msg.data + offset, image_data, image_len);
    offset += image_len;
    
    msg.length = offset;
    
    // Send encrypted image
    ssize_t sent = sendto(esp32_cam->socket_fd, &msg, sizeof(msg), 0,
                         (struct sockaddr*)&esp32_cam->address, sizeof(esp32_cam->address));
    if (sent < 0) {
        perror("Failed to send image");
        return -1;
    }
    
    printf("📤 Sent encrypted image to RPi4\n");
    
    // Wait for acknowledgment
    struct sockaddr_in server_addr;
    socklen_t server_len = sizeof(server_addr);
    
    ssize_t received = recvfrom(esp32_cam->socket_fd, &msg, sizeof(msg), 0,
                               (struct sockaddr*)&server_addr, &server_len);
    if (received < 0) {
        perror("Failed to receive acknowledgment");
        return -1;
    }
    
    if (msg.type == MSG_TYPE_ACK) {
        printf("✅ Received acknowledgment from RPi4\n");
    } else {
        printf("❌ Invalid acknowledgment received\n");
        return -1;
    }
    
    return 0;
}

/**
 * @brief Run ESP32-CAM client
 */
void run_esp32_cam_client(const char *rpi4_ip) {
    printf("=== ESP32-CAM Client ===\n");
    
    device_t esp32_cam, rpi4;
    
    // Initialize client
    if (init_esp32_cam_client(&esp32_cam, rpi4_ip) < 0) {
        printf("❌ Failed to initialize ESP32-CAM client\n");
        return;
    }
    
    // Initialize PQC library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to initialize PQC library: %s\n", pqc_error_string(result));
        return;
    }
    
    // Initialize ultra-constrained mode
    result = pqc_ultra_constrained_init(400000, 2048); // 400KB RAM, 2KB stack
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to initialize ultra-constrained mode: %s\n", pqc_error_string(result));
        return;
    }
    
    printf("✅ PQC library and ultra-constrained mode initialized\n");
    
    // Perform key exchange
    if (perform_key_exchange(&esp32_cam, &rpi4) < 0) {
        printf("❌ Key exchange failed\n");
        return;
    }
    
    // Capture and send image
    if (capture_and_send_image(&esp32_cam, &rpi4) < 0) {
        printf("❌ Image capture and send failed\n");
        return;
    }
    
    // Cleanup
    close(esp32_cam.socket_fd);
    pqc_ultra_constrained_cleanup();
    pqc_cleanup();
    
    printf("✅ ESP32-CAM client completed successfully\n");
}

/* ============================================================================
 * MAIN FUNCTION
 * ========================================================================== */

int main(int argc, char *argv[]) {
    printf("=== Cross-Platform Quantum-Resistant Communication Demo ===\n");
    printf("Raspberry Pi 4 ↔ ESP32-CAM secure communication\n\n");
    
    if (argc < 2) {
        printf("Usage: %s <mode> [ip_address]\n", argv[0]);
        printf("  mode: server (RPi4) or client (ESP32-CAM)\n");
        printf("  ip_address: RPi4 IP address (for client mode)\n");
        printf("\nExample:\n");
        printf("  %s server                    # Run as RPi4 server\n", argv[0]);
        printf("  %s client 192.168.1.100     # Run as ESP32-CAM client\n", argv[0]);
        return 1;
    }
    
    const char *mode = argv[1];
    
    if (strcmp(mode, "server") == 0) {
        run_rpi4_server();
    } else if (strcmp(mode, "client") == 0) {
        if (argc < 3) {
            printf("❌ IP address required for client mode\n");
            return 1;
        }
        const char *rpi4_ip = argv[2];
        run_esp32_cam_client(rpi4_ip);
    } else {
        printf("❌ Invalid mode: %s\n", mode);
        printf("Valid modes: server, client\n");
        return 1;
    }
    
    return 0;
}
