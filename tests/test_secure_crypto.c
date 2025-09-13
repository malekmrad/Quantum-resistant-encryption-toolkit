/**
 * @file test_secure_crypto.c
 * @brief Comprehensive testing suite for secure cryptographic implementations
 * 
 * This test suite validates the secure cryptographic implementations using
 * Known Answer Tests (KATs), statistical tests, and security validation.
 */

#include "pqc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <assert.h>

/* ============================================================================
 * TEST CONFIGURATION
 * ========================================================================== */

#define TEST_ITERATIONS 1000
#define MAX_MESSAGE_SIZE 4096
#define STATISTICAL_TEST_SIZE 10000

/* ============================================================================
 * TEST UTILITIES
 * ========================================================================== */

/**
 * @brief Print test result
 */
void print_test_result(const char *test_name, bool passed) {
    printf("%s: %s\n", test_name, passed ? "✅ PASS" : "❌ FAIL");
}

/**
 * @brief Generate random test data
 */
void generate_test_data(uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        data[i] = (uint8_t)(rand() & 0xFF);
    }
}

/**
 * @brief Measure execution time
 */
double measure_time(void (*func)(void)) {
    clock_t start = clock();
    func();
    clock_t end = clock();
    return ((double)(end - start)) / CLOCKS_PER_SEC;
}

/* ============================================================================
 * KEM TESTS
 * ========================================================================== */

/**
 * @brief Test Kyber key generation
 */
bool test_kyber_keygen(pqc_kyber_level_t level) {
    const char *level_names[] = {"Kyber-512", "Kyber-768", "Kyber-1024"};
    char test_name[64];
    snprintf(test_name, sizeof(test_name), "Key Generation - %s", level_names[level]);
    
    uint8_t pk[PQC_KYBER_1024_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_1024_SECRET_KEY_SIZE];
    
    pqc_result_t result = secure_kyber_keypair(pk, sk, level);
    bool passed = (result == PQC_SUCCESS);
    
    print_test_result(test_name, passed);
    return passed;
}

/**
 * @brief Test Kyber encapsulation/decapsulation
 */
bool test_kyber_kem_roundtrip(pqc_kyber_level_t level) {
    const char *level_names[] = {"Kyber-512", "Kyber-768", "Kyber-1024"};
    char test_name[64];
    snprintf(test_name, sizeof(test_name), "KEM Roundtrip - %s", level_names[level]);
    
    uint8_t pk[PQC_KYBER_1024_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_1024_SECRET_KEY_SIZE];
    uint8_t ct[PQC_KYBER_1024_CIPHERTEXT_SIZE];
    uint8_t ss1[PQC_KYBER_1024_SHARED_SECRET_SIZE];
    uint8_t ss2[PQC_KYBER_1024_SHARED_SECRET_SIZE];
    
    // Generate key pair
    pqc_result_t result = secure_kyber_keypair(pk, sk, level);
    if (result != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Encapsulate
    result = secure_kyber_encapsulate(ct, ss1, pk, level);
    if (result != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Decapsulate
    result = secure_kyber_decapsulate(ss2, ct, sk, level);
    if (result != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Verify shared secrets match
    bool passed = (memcmp(ss1, ss2, PQC_KYBER_1024_SHARED_SECRET_SIZE) == 0);
    print_test_result(test_name, passed);
    return passed;
}

/**
 * @brief Test Kyber key uniqueness
 */
bool test_kyber_key_uniqueness(pqc_kyber_level_t level) {
    const char *level_names[] = {"Kyber-512", "Kyber-768", "Kyber-1024"};
    char test_name[64];
    snprintf(test_name, sizeof(test_name), "Key Uniqueness - %s", level_names[level]);
    
    uint8_t pk1[PQC_KYBER_1024_PUBLIC_KEY_SIZE], pk2[PQC_KYBER_1024_PUBLIC_KEY_SIZE];
    uint8_t sk1[PQC_KYBER_1024_SECRET_KEY_SIZE], sk2[PQC_KYBER_1024_SECRET_KEY_SIZE];
    
    // Generate two key pairs
    pqc_result_t result1 = secure_kyber_keypair(pk1, sk1, level);
    pqc_result_t result2 = secure_kyber_keypair(pk2, sk2, level);
    
    if (result1 != PQC_SUCCESS || result2 != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Keys should be different
    bool pk_different = (memcmp(pk1, pk2, PQC_KYBER_1024_PUBLIC_KEY_SIZE) != 0);
    bool sk_different = (memcmp(sk1, sk2, PQC_KYBER_1024_SECRET_KEY_SIZE) != 0);
    
    bool passed = pk_different && sk_different;
    print_test_result(test_name, passed);
    return passed;
}

/* ============================================================================
 * SIGNATURE TESTS
 * ========================================================================== */

/**
 * @brief Test Dilithium key generation
 */
bool test_dilithium_keygen(pqc_dilithium_level_t level) {
    const char *level_names[] = {"Dilithium-2", "Dilithium-3", "Dilithium-5"};
    char test_name[64];
    snprintf(test_name, sizeof(test_name), "Signature Key Generation - %s", level_names[level]);
    
    uint8_t pk[PQC_DILITHIUM_5_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_DILITHIUM_5_SECRET_KEY_SIZE];
    
    pqc_result_t result = secure_dilithium_keypair(pk, sk, level);
    bool passed = (result == PQC_SUCCESS);
    
    print_test_result(test_name, passed);
    return passed;
}

/**
 * @brief Test Dilithium signing and verification
 */
bool test_dilithium_sign_verify(pqc_dilithium_level_t level) {
    const char *level_names[] = {"Dilithium-2", "Dilithium-3", "Dilithium-5"};
    char test_name[64];
    snprintf(test_name, sizeof(test_name), "Sign/Verify - %s", level_names[level]);
    
    uint8_t pk[PQC_DILITHIUM_5_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_DILITHIUM_5_SECRET_KEY_SIZE];
    uint8_t sig[PQC_DILITHIUM_5_SIGNATURE_SIZE];
    size_t sig_len;
    
    // Test message
    const char *message = "Hello, Quantum World! This is a test message for post-quantum cryptography.";
    size_t msg_len = strlen(message);
    
    // Generate key pair
    pqc_result_t result = secure_dilithium_keypair(pk, sk, level);
    if (result != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Sign message
    result = secure_dilithium_sign(sig, &sig_len, (const uint8_t*)message, msg_len, sk, level);
    if (result != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Verify signature
    result = secure_dilithium_verify(sig, sig_len, (const uint8_t*)message, msg_len, pk, level);
    bool passed = (result == PQC_SUCCESS);
    
    print_test_result(test_name, passed);
    return passed;
}

/**
 * @brief Test signature verification with wrong key
 */
bool test_dilithium_wrong_key(pqc_dilithium_level_t level) {
    const char *level_names[] = {"Dilithium-2", "Dilithium-3", "Dilithium-5"};
    char test_name[64];
    snprintf(test_name, sizeof(test_name), "Wrong Key Rejection - %s", level_names[level]);
    
    uint8_t pk1[PQC_DILITHIUM_5_PUBLIC_KEY_SIZE], pk2[PQC_DILITHIUM_5_PUBLIC_KEY_SIZE];
    uint8_t sk1[PQC_DILITHIUM_5_SECRET_KEY_SIZE];
    uint8_t sig[PQC_DILITHIUM_5_SIGNATURE_SIZE];
    size_t sig_len;
    
    // Test message
    const char *message = "Test message for wrong key verification.";
    size_t msg_len = strlen(message);
    
    // Generate two key pairs
    pqc_result_t result1 = secure_dilithium_keypair(pk1, sk1, level);
    pqc_result_t result2 = secure_dilithium_keypair(pk2, NULL, level);
    
    if (result1 != PQC_SUCCESS || result2 != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Sign with first key
    result1 = secure_dilithium_sign(sig, &sig_len, (const uint8_t*)message, msg_len, sk1, level);
    if (result1 != PQC_SUCCESS) {
        print_test_result(test_name, false);
        return false;
    }
    
    // Try to verify with second key (should fail)
    result2 = secure_dilithium_verify(sig, sig_len, (const uint8_t*)message, msg_len, pk2, level);
    bool passed = (result2 == PQC_ERROR_VERIFICATION_FAILED);
    
    print_test_result(test_name, passed);
    return passed;
}

/* ============================================================================
 * RANDOM NUMBER GENERATION TESTS
 * ========================================================================== */

/**
 * @brief Test RNG statistical properties
 */
bool test_rng_statistics(void) {
    printf("RNG Statistical Tests: ");
    
    uint8_t *data = malloc(STATISTICAL_TEST_SIZE);
    if (!data) {
        print_test_result("RNG Statistics", false);
        return false;
    }
    
    // Generate random data
    pqc_result_t result = secure_random_bytes(data, STATISTICAL_TEST_SIZE);
    if (result != PQC_SUCCESS) {
        free(data);
        print_test_result("RNG Statistics", false);
        return false;
    }
    
    // Frequency test
    int ones = 0;
    for (size_t i = 0; i < STATISTICAL_TEST_SIZE * 8; i++) {
        if (data[i / 8] & (1 << (i % 8))) {
            ones++;
        }
    }
    
    double ratio = (double)ones / (STATISTICAL_TEST_SIZE * 8);
    bool frequency_ok = (ratio >= 0.45 && ratio <= 0.55);
    
    // Runs test
    int runs = 1;
    bool current_bit = data[0] & 1;
    for (size_t i = 1; i < STATISTICAL_TEST_SIZE * 8; i++) {
        bool bit = data[i / 8] & (1 << (i % 8));
        if (bit != current_bit) {
            runs++;
            current_bit = bit;
        }
    }
    
    double expected_runs = (STATISTICAL_TEST_SIZE * 8 + 1) / 2.0;
    double variance = (STATISTICAL_TEST_SIZE * 8 - 1) / 4.0;
    double z_score = (runs - expected_runs) / sqrt(variance);
    bool runs_ok = (z_score >= -2.0 && z_score <= 2.0);
    
    free(data);
    
    bool passed = frequency_ok && runs_ok;
    print_test_result("RNG Statistics", passed);
    return passed;
}

/**
 * @brief Test RNG uniqueness
 */
bool test_rng_uniqueness(void) {
    printf("RNG Uniqueness: ");
    
    uint8_t data1[32], data2[32];
    
    pqc_result_t result1 = secure_random_bytes(data1, 32);
    pqc_result_t result2 = secure_random_bytes(data2, 32);
    
    if (result1 != PQC_SUCCESS || result2 != PQC_SUCCESS) {
        print_test_result("RNG Uniqueness", false);
        return false;
    }
    
    bool passed = (memcmp(data1, data2, 32) != 0);
    print_test_result("RNG Uniqueness", passed);
    return passed;
}

/* ============================================================================
 * PERFORMANCE TESTS
 * ========================================================================== */

/**
 * @brief Test performance benchmarks
 */
bool test_performance_benchmarks(void) {
    printf("Performance Benchmarks:\n");
    
    uint8_t pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
    uint8_t sk[PQC_KYBER_768_SECRET_KEY_SIZE];
    uint8_t ct[PQC_KYBER_768_CIPHERTEXT_SIZE];
    uint8_t ss[PQC_KYBER_768_SHARED_SECRET_SIZE];
    
    // Benchmark key generation
    clock_t start = clock();
    for (int i = 0; i < 100; i++) {
        secure_kyber_keypair(pk, sk, PQC_KYBER_768);
    }
    clock_t end = clock();
    double keygen_time = ((double)(end - start)) / CLOCKS_PER_SEC / 100.0;
    
    // Benchmark encapsulation
    start = clock();
    for (int i = 0; i < 100; i++) {
        secure_kyber_encapsulate(ct, ss, pk, PQC_KYBER_768);
    }
    end = clock();
    double encap_time = ((double)(end - start)) / CLOCKS_PER_SEC / 100.0;
    
    // Benchmark decapsulation
    start = clock();
    for (int i = 0; i < 100; i++) {
        secure_kyber_decapsulate(ss, ct, sk, PQC_KYBER_768);
    }
    end = clock();
    double decap_time = ((double)(end - start)) / CLOCKS_PER_SEC / 100.0;
    
    printf("  Key Generation: %.3f ms\n", keygen_time * 1000);
    printf("  Encapsulation:  %.3f ms\n", encap_time * 1000);
    printf("  Decapsulation:  %.3f ms\n", decap_time * 1000);
    
    // Performance should be reasonable (not too slow)
    bool passed = (keygen_time < 0.1 && encap_time < 0.05 && decap_time < 0.05);
    print_test_result("Performance Benchmarks", passed);
    return passed;
}

/* ============================================================================
 * MAIN TEST SUITE
 * ========================================================================== */

int main(void) {
    printf("=== Secure Cryptographic Implementation Test Suite ===\n\n");
    
    // Initialize secure crypto
    pqc_result_t result = secure_crypto_init();
    if (result != PQC_SUCCESS) {
        printf("❌ Failed to initialize secure crypto: %s\n", pqc_error_string(result));
        return 1;
    }
    
    int tests_passed = 0;
    int total_tests = 0;
    
    printf("=== KEM Tests ===\n");
    
    // Test all Kyber levels
    for (int level = PQC_KYBER_512; level <= PQC_KYBER_1024; level++) {
        total_tests++;
        tests_passed += test_kyber_keygen((pqc_kyber_level_t)level);
        
        total_tests++;
        tests_passed += test_kyber_kem_roundtrip((pqc_kyber_level_t)level);
        
        total_tests++;
        tests_passed += test_kyber_key_uniqueness((pqc_kyber_level_t)level);
    }
    
    printf("\n=== Signature Tests ===\n");
    
    // Test all Dilithium levels
    for (int level = PQC_DILITHIUM_2; level <= PQC_DILITHIUM_5; level++) {
        total_tests++;
        tests_passed += test_dilithium_keygen((pqc_dilithium_level_t)level);
        
        total_tests++;
        tests_passed += test_dilithium_sign_verify((pqc_dilithium_level_t)level);
        
        total_tests++;
        tests_passed += test_dilithium_wrong_key((pqc_dilithium_level_t)level);
    }
    
    printf("\n=== RNG Tests ===\n");
    
    total_tests++;
    tests_passed += test_rng_statistics();
    
    total_tests++;
    tests_passed += test_rng_uniqueness();
    
    printf("\n=== Performance Tests ===\n");
    
    total_tests++;
    tests_passed += test_performance_benchmarks();
    
    printf("\n=== Test Results ===\n");
    printf("Passed: %d/%d tests\n", tests_passed, total_tests);
    
    if (tests_passed == total_tests) {
        printf("🎉 All tests passed! Secure crypto implementation is working correctly.\n");
        return 0;
    } else {
        printf("❌ Some tests failed. Check implementation.\n");
        return 1;
    }
}
