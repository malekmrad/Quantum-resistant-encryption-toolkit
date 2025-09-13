/**
 * @file test_liboqs.c
 * @brief Test liboqs integration and verify cryptographic implementations
 */

#include <oqs/oqs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/**
 * @brief Test Kyber KEM implementation
 */
int test_kyber_kem(const char *alg_name) {
    printf("Testing %s...\n", alg_name);
    
    OQS_KEM *kem = OQS_KEM_new(alg_name);
    if (kem == NULL) {
        printf("❌ %s not available\n", alg_name);
        return 0;
    }
    
    uint8_t *public_key = malloc(kem->length_public_key);
    uint8_t *secret_key = malloc(kem->length_secret_key);
    uint8_t *ciphertext = malloc(kem->length_ciphertext);
    uint8_t *shared_secret_e = malloc(kem->length_shared_secret);
    uint8_t *shared_secret_d = malloc(kem->length_shared_secret);
    
    if (!public_key || !secret_key || !ciphertext || !shared_secret_e || !shared_secret_d) {
        printf("❌ Memory allocation failed\n");
        goto cleanup;
    }
    
    // Generate key pair
    OQS_STATUS status = OQS_KEM_keypair(kem, public_key, secret_key);
    if (status != OQS_SUCCESS) {
        printf("❌ Key generation failed\n");
        goto cleanup;
    }
    
    // Encapsulate
    status = OQS_KEM_encaps(kem, ciphertext, shared_secret_e, public_key);
    if (status != OQS_SUCCESS) {
        printf("❌ Encapsulation failed\n");
        goto cleanup;
    }
    
    // Decapsulate
    status = OQS_KEM_decaps(kem, shared_secret_d, ciphertext, secret_key);
    if (status != OQS_SUCCESS) {
        printf("❌ Decapsulation failed\n");
        goto cleanup;
    }
    
    // Verify shared secrets match
    if (memcmp(shared_secret_e, shared_secret_d, kem->length_shared_secret) != 0) {
        printf("❌ Shared secrets don't match\n");
        goto cleanup;
    }
    
    printf("✅ %s test passed\n", alg_name);
    
cleanup:
    free(public_key);
    free(secret_key);
    free(ciphertext);
    free(shared_secret_e);
    free(shared_secret_d);
    OQS_KEM_free(kem);
    
    return 1;
}

/**
 * @brief Test Dilithium signature implementation
 */
int test_dilithium_sig(const char *alg_name) {
    printf("Testing %s...\n", alg_name);
    
    OQS_SIG *sig = OQS_SIG_new(alg_name);
    if (sig == NULL) {
        printf("❌ %s not available\n", alg_name);
        return 0;
    }
    
    uint8_t *public_key = malloc(sig->length_public_key);
    uint8_t *secret_key = malloc(sig->length_secret_key);
    uint8_t *signature = malloc(sig->length_signature);
    size_t signature_len;
    
    if (!public_key || !secret_key || !signature) {
        printf("❌ Memory allocation failed\n");
        goto cleanup;
    }
    
    // Test message
    const char *message = "Hello, Quantum World!";
    size_t message_len = strlen(message);
    
    // Generate key pair
    OQS_STATUS status = OQS_SIG_keypair(sig, public_key, secret_key);
    if (status != OQS_SUCCESS) {
        printf("❌ Key generation failed\n");
        goto cleanup;
    }
    
    // Sign message
    status = OQS_SIG_sign(sig, signature, &signature_len, (const uint8_t*)message, message_len, secret_key);
    if (status != OQS_SUCCESS) {
        printf("❌ Signing failed\n");
        goto cleanup;
    }
    
    // Verify signature
    status = OQS_SIG_verify(sig, (const uint8_t*)message, message_len, signature, signature_len, public_key);
    if (status != OQS_SUCCESS) {
        printf("❌ Verification failed\n");
        goto cleanup;
    }
    
    printf("✅ %s test passed\n", alg_name);
    
cleanup:
    free(public_key);
    free(secret_key);
    free(signature);
    OQS_SIG_free(sig);
    
    return 1;
}

/**
 * @brief Test RNG quality
 */
int test_rng_quality(void) {
    printf("Testing RNG quality...\n");
    
    uint8_t random_bytes[1000];
    OQS_STATUS status = OQS_randombytes(random_bytes, sizeof(random_bytes));
    
    if (status != OQS_SUCCESS) {
        printf("❌ RNG failed\n");
        return 0;
    }
    
    // Basic statistical tests
    int ones = 0;
    for (size_t i = 0; i < sizeof(random_bytes) * 8; i++) {
        if (random_bytes[i / 8] & (1 << (i % 8))) {
            ones++;
        }
    }
    
    double ratio = (double)ones / (sizeof(random_bytes) * 8);
    if (ratio < 0.4 || ratio > 0.6) {
        printf("❌ RNG bias detected (ratio: %.3f)\n", ratio);
        return 0;
    }
    
    printf("✅ RNG quality test passed\n");
    return 1;
}

int main(void) {
    printf("=== liboqs Integration Test ===\n\n");
    
    // Initialize liboqs
    OQS_init();
    
    int tests_passed = 0;
    int total_tests = 0;
    
    // Test Kyber algorithms
    const char *kyber_algs[] = {
        "Kyber512",
        "Kyber768", 
        "Kyber1024"
    };
    
    for (int i = 0; i < 3; i++) {
        total_tests++;
        tests_passed += test_kyber_kem(kyber_algs[i]);
    }
    
    // Test Dilithium algorithms
    const char *dilithium_algs[] = {
        "Dilithium2",
        "Dilithium3",
        "Dilithium5"
    };
    
    for (int i = 0; i < 3; i++) {
        total_tests++;
        tests_passed += test_dilithium_sig(dilithium_algs[i]);
    }
    
    // Test RNG
    total_tests++;
    tests_passed += test_rng_quality();
    
    printf("\n=== Test Results ===\n");
    printf("Passed: %d/%d tests\n", tests_passed, total_tests);
    
    if (tests_passed == total_tests) {
        printf("🎉 All tests passed! liboqs integration successful.\n");
        return 0;
    } else {
        printf("❌ Some tests failed. Check liboqs installation.\n");
        return 1;
    }
}
