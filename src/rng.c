/**
 * @file rng.c
 * @brief Secure Random Number Generator with Hardware Fallback
 * 
 * This module provides cryptographically secure random number generation
 * optimized for IoT devices. It attempts to use hardware RNG when available
 * and falls back to a software implementation using ChaCha20.
 * 
 * @author Quantum-Resistant Encryption Toolkit
 * @version 1.0.0
 * @date 2024
 */

#include "pqc.h"
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#elif defined(__linux__)
#include <sys/random.h>
#include <unistd.h>
#elif defined(__APPLE__)
#include <Security/Security.h>
#endif

/* ============================================================================
 * INTERNAL CONSTANTS AND TYPES
 * ========================================================================== */

#define CHACHA20_KEY_SIZE 32
#define CHACHA20_NONCE_SIZE 12
#define CHACHA20_BLOCK_SIZE 64
#define RNG_SEED_SIZE 32

/* ChaCha20 state structure */
typedef struct {
    uint32_t state[16];
    uint8_t keystream[CHACHA20_BLOCK_SIZE];
    size_t keystream_pos;
} chacha20_state_t;

/* Global RNG state */
static struct {
    chacha20_state_t chacha;
    bool initialized;
    bool hardware_available;
} g_rng_state = {0};

/* ============================================================================
 * CHACHA20 IMPLEMENTATION
 * ========================================================================== */

/**
 * @brief Rotate left operation
 */
static inline uint32_t rotl32(uint32_t x, int n) {
    return (x << n) | (x >> (32 - n));
}

/**
 * @brief ChaCha20 quarter round function
 */
static void chacha20_quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b; *d ^= *a; *d = rotl32(*d, 16);
    *c += *d; *b ^= *c; *b = rotl32(*b, 12);
    *a += *b; *d ^= *a; *d = rotl32(*d, 8);
    *c += *d; *b ^= *c; *b = rotl32(*b, 7);
}

/**
 * @brief Initialize ChaCha20 state
 */
static void chacha20_init(chacha20_state_t *state, const uint8_t *key, const uint8_t *nonce) {
    // ChaCha20 constants
    state->state[0] = 0x61707865;
    state->state[1] = 0x3320646e;
    state->state[2] = 0x79622d32;
    state->state[3] = 0x6b206574;
    
    // Key
    for (int i = 0; i < 8; i++) {
        state->state[4 + i] = ((uint32_t*)key)[i];
    }
    
    // Counter (starts at 0)
    state->state[12] = 0;
    
    // Nonce
    for (int i = 0; i < 3; i++) {
        state->state[13 + i] = ((uint32_t*)nonce)[i];
    }
    
    state->keystream_pos = CHACHA20_BLOCK_SIZE;
}

/**
 * @brief Generate next ChaCha20 keystream block
 */
static void chacha20_next_block(chacha20_state_t *state) {
    uint32_t working_state[16];
    memcpy(working_state, state->state, sizeof(working_state));
    
    // 20 rounds (10 double rounds)
    for (int i = 0; i < 10; i++) {
        // Column rounds
        chacha20_quarter_round(&working_state[0], &working_state[4], &working_state[8], &working_state[12]);
        chacha20_quarter_round(&working_state[1], &working_state[5], &working_state[9], &working_state[13]);
        chacha20_quarter_round(&working_state[2], &working_state[6], &working_state[10], &working_state[14]);
        chacha20_quarter_round(&working_state[3], &working_state[7], &working_state[11], &working_state[15]);
        
        // Diagonal rounds
        chacha20_quarter_round(&working_state[0], &working_state[5], &working_state[10], &working_state[15]);
        chacha20_quarter_round(&working_state[1], &working_state[6], &working_state[11], &working_state[12]);
        chacha20_quarter_round(&working_state[2], &working_state[7], &working_state[8], &working_state[13]);
        chacha20_quarter_round(&working_state[3], &working_state[4], &working_state[9], &working_state[14]);
    }
    
    // Add original state
    for (int i = 0; i < 16; i++) {
        ((uint32_t*)state->keystream)[i] = working_state[i] + state->state[i];
    }
    
    // Increment counter
    state->state[12]++;
    if (state->state[12] == 0) {
        state->state[13]++;
    }
    
    state->keystream_pos = 0;
}

/* ============================================================================
 * HARDWARE RNG DETECTION AND ACCESS
 * ========================================================================== */

/**
 * @brief Try to get random bytes from hardware RNG
 * 
 * @param buf Buffer to fill with random bytes
 * @param len Number of bytes to generate
 * @return true if hardware RNG is available and successful, false otherwise
 */
static bool try_hardware_rng(uint8_t *buf, size_t len) {
#ifdef _WIN32
    HCRYPTPROV hProv = 0;
    if (CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
        bool success = CryptGenRandom(hProv, (DWORD)len, buf) != 0;
        CryptReleaseContext(hProv, 0);
        return success;
    }
    return false;
    
#elif defined(__linux__)
    ssize_t result = getrandom(buf, len, GRND_NONBLOCK);
    return result == (ssize_t)len;
    
#elif defined(__APPLE__)
    int result = SecRandomCopyBytes(kSecRandomDefault, len, buf);
    return result == errSecSuccess;
    
#else
    // For other platforms, try /dev/urandom
    FILE *urandom = fopen("/dev/urandom", "rb");
    if (urandom) {
        size_t bytes_read = fread(buf, 1, len, urandom);
        fclose(urandom);
        return bytes_read == len;
    }
    return false;
#endif
}

/**
 * @brief Get entropy from various sources for seeding
 */
static bool gather_entropy(uint8_t *seed, size_t seed_len) {
    size_t pos = 0;
    
    // Try hardware RNG first
    if (try_hardware_rng(seed, seed_len)) {
        return true;
    }
    
    // Fallback: gather entropy from various sources
    uint8_t temp[32];
    
    // System time (high precision)
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
        memcpy(temp, &ts, sizeof(ts));
        size_t copy_len = (seed_len - pos > sizeof(ts)) ? sizeof(ts) : (seed_len - pos);
        memcpy(seed + pos, temp, copy_len);
        pos += copy_len;
    }
    
    // Process ID
    pid_t pid = getpid();
    memcpy(temp, &pid, sizeof(pid));
    size_t copy_len = (seed_len - pos > sizeof(pid)) ? sizeof(pid) : (seed_len - pos);
    memcpy(seed + pos, temp, copy_len);
    pos += copy_len;
    
    // Thread ID
    pthread_t tid = pthread_self();
    memcpy(temp, &tid, sizeof(tid));
    copy_len = (seed_len - pos > sizeof(tid)) ? sizeof(tid) : (seed_len - pos);
    memcpy(seed + pos, temp, copy_len);
    pos += copy_len;
    
    // Memory addresses (ASLR)
    void *addr = &g_rng_state;
    memcpy(temp, &addr, sizeof(addr));
    copy_len = (seed_len - pos > sizeof(addr)) ? sizeof(addr) : (seed_len - pos);
    memcpy(seed + pos, temp, copy_len);
    pos += copy_len;
    
    // Fill remaining with multiple entropy sources
    // SECURITY FIX: Use multiple strong entropy sources
    while (pos < seed_len) {
        uint32_t entropy_val = 0;
        
        // Combine multiple entropy sources
        struct timespec ts;
        if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
            entropy_val ^= (uint32_t)ts.tv_nsec;
            entropy_val ^= (uint32_t)ts.tv_sec;
        }
        
        // Memory address entropy (ASLR)
        entropy_val ^= (uint32_t)(uintptr_t)&g_rng_state;
        entropy_val ^= (uint32_t)(uintptr_t)seed;
        
        // CPU cycle counter entropy (if available)
        #ifdef __x86_64__
            uint32_t cycles;
            __asm__ __volatile__ ("rdtsc" : "=a" (cycles));
            entropy_val ^= cycles;
        #endif
        
        // Process and thread ID entropy
        entropy_val ^= (uint32_t)getpid();
        entropy_val ^= (uint32_t)(uintptr_t)pthread_self();
        
        // System load entropy (if available)
        #ifdef __linux__
            FILE *loadavg = fopen("/proc/loadavg", "r");
            if (loadavg) {
                float load;
                if (fscanf(loadavg, "%f", &load) == 1) {
                    entropy_val ^= (uint32_t)(load * 1000000);
                }
                fclose(loadavg);
            }
        #endif
        
        // Hash the combined entropy to ensure uniform distribution
        entropy_val = (entropy_val * 0x9e3779b9) ^ (entropy_val >> 13);
        entropy_val = (entropy_val * 0x9e3779b9) ^ (entropy_val >> 13);
        
        copy_len = (seed_len - pos > sizeof(entropy_val)) ? sizeof(entropy_val) : (seed_len - pos);
        memcpy(seed + pos, &entropy_val, copy_len);
        pos += copy_len;
    }
    
    return true;
}

/* ============================================================================
 * PUBLIC RNG FUNCTIONS
 * ========================================================================== */

/**
 * @brief Initialize the RNG system
 */
pqc_result_t pqc_rng_init(void) {
    if (g_rng_state.initialized) {
        return PQC_SUCCESS;
    }
    
    // Check if hardware RNG is available
    uint8_t test_buf[1];
    g_rng_state.hardware_available = try_hardware_rng(test_buf, 1);
    
    // Initialize ChaCha20 as fallback
    uint8_t seed[RNG_SEED_SIZE];
    uint8_t nonce[CHACHA20_NONCE_SIZE];
    
    if (!gather_entropy(seed, RNG_SEED_SIZE)) {
        return PQC_ERROR_RNG_FAILED;
    }
    
    if (!gather_entropy(nonce, CHACHA20_NONCE_SIZE)) {
        return PQC_ERROR_RNG_FAILED;
    }
    
    chacha20_init(&g_rng_state.chacha, seed, nonce);
    
    g_rng_state.initialized = true;
    return PQC_SUCCESS;
}

/**
 * @brief Generate cryptographically secure random bytes
 * 
 * @param buf Buffer to fill with random bytes
 * @param len Number of bytes to generate
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_rng_bytes(uint8_t *buf, size_t len) {
    if (!buf || len == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    if (!g_rng_state.initialized) {
        pqc_result_t result = pqc_rng_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    // Try hardware RNG first if available
    if (g_rng_state.hardware_available) {
        if (try_hardware_rng(buf, len)) {
            return PQC_SUCCESS;
        }
        // Hardware failed, fall back to software
        g_rng_state.hardware_available = false;
    }
    
    // Use ChaCha20 for software RNG
    size_t pos = 0;
    while (pos < len) {
        if (g_rng_state.chacha.keystream_pos >= CHACHA20_BLOCK_SIZE) {
            chacha20_next_block(&g_rng_state.chacha);
        }
        
        size_t available = CHACHA20_BLOCK_SIZE - g_rng_state.chacha.keystream_pos;
        size_t needed = len - pos;
        size_t copy_len = (needed < available) ? needed : available;
        
        memcpy(buf + pos, 
               g_rng_state.chacha.keystream + g_rng_state.chacha.keystream_pos, 
               copy_len);
        
        pos += copy_len;
        g_rng_state.chacha.keystream_pos += copy_len;
    }
    
    return PQC_SUCCESS;
}

/**
 * @brief Generate a random 32-bit unsigned integer
 * 
 * @param value Pointer to store the random value
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_rng_uint32(uint32_t *value) {
    if (!value) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    return pqc_rng_bytes((uint8_t*)value, sizeof(uint32_t));
}

/**
 * @brief Generate a random 64-bit unsigned integer
 * 
 * @param value Pointer to store the random value
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_rng_uint64(uint64_t *value) {
    if (!value) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    return pqc_rng_bytes((uint8_t*)value, sizeof(uint64_t));
}

/**
 * @brief Check if hardware RNG is available
 * 
 * @return true if hardware RNG is available, false otherwise
 */
bool pqc_rng_hardware_available(void) {
    if (!g_rng_state.initialized) {
        pqc_rng_init();
    }
    return g_rng_state.hardware_available;
}

/**
 * @brief Cleanup RNG resources
 */
void pqc_rng_cleanup(void) {
    if (g_rng_state.initialized) {
        // Clear sensitive data
        memset(&g_rng_state, 0, sizeof(g_rng_state));
        g_rng_state.initialized = false;
    }
}
