/**
 * @file api.c
 * @brief Public API Wrappers and Utility Functions
 * 
 * This module provides the main public API functions that wrap the internal
 * implementations and provide size information and error handling utilities.
 * 
 * @author Quantum-Resistant Encryption Toolkit
 * @version 1.0.0
 * @date 2024
 */

#include "pqc.h"
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

/* ============================================================================
 * GLOBAL STATE
 * ========================================================================== */

static bool g_pqc_initialized = false;

/* ============================================================================
 * INITIALIZATION AND CLEANUP
 * ========================================================================== */

/**
 * @brief Initialize the PQC library
 */
pqc_result_t pqc_init(void) {
    if (g_pqc_initialized) {
        return PQC_SUCCESS;
    }
    
    // Initialize secure cryptographic system
    pqc_result_t result = secure_crypto_init();
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    g_pqc_initialized = true;
    return PQC_SUCCESS;
}

/**
 * @brief Cleanup the PQC library
 */
void pqc_cleanup(void) {
    if (g_pqc_initialized) {
        secure_crypto_cleanup();
        g_pqc_initialized = false;
    }
}

/* ============================================================================
 * SIZE QUERY FUNCTIONS
 * ========================================================================== */

/**
 * @brief Get the size of a Kyber public key
 */
size_t pqc_kyber_public_key_size(pqc_kyber_level_t level) {
    switch (level) {
        case PQC_KYBER_512:
            return PQC_KYBER_512_PUBLIC_KEY_SIZE;
        case PQC_KYBER_768:
            return PQC_KYBER_768_PUBLIC_KEY_SIZE;
        case PQC_KYBER_1024:
            return PQC_KYBER_1024_PUBLIC_KEY_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a Kyber secret key
 */
size_t pqc_kyber_secret_key_size(pqc_kyber_level_t level) {
    switch (level) {
        case PQC_KYBER_512:
            return PQC_KYBER_512_SECRET_KEY_SIZE;
        case PQC_KYBER_768:
            return PQC_KYBER_768_SECRET_KEY_SIZE;
        case PQC_KYBER_1024:
            return PQC_KYBER_1024_SECRET_KEY_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a Kyber ciphertext
 */
size_t pqc_kyber_ciphertext_size(pqc_kyber_level_t level) {
    switch (level) {
        case PQC_KYBER_512:
            return PQC_KYBER_512_CIPHERTEXT_SIZE;
        case PQC_KYBER_768:
            return PQC_KYBER_768_CIPHERTEXT_SIZE;
        case PQC_KYBER_1024:
            return PQC_KYBER_1024_CIPHERTEXT_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a Kyber shared secret
 */
size_t pqc_kyber_shared_secret_size(pqc_kyber_level_t level) {
    switch (level) {
        case PQC_KYBER_512:
            return PQC_KYBER_512_SHARED_SECRET_SIZE;
        case PQC_KYBER_768:
            return PQC_KYBER_768_SHARED_SECRET_SIZE;
        case PQC_KYBER_1024:
            return PQC_KYBER_1024_SHARED_SECRET_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a Dilithium public key
 */
size_t pqc_dilithium_public_key_size(pqc_dilithium_level_t level) {
    switch (level) {
        case PQC_DILITHIUM_2:
            return PQC_DILITHIUM_2_PUBLIC_KEY_SIZE;
        case PQC_DILITHIUM_3:
            return PQC_DILITHIUM_3_PUBLIC_KEY_SIZE;
        case PQC_DILITHIUM_5:
            return PQC_DILITHIUM_5_PUBLIC_KEY_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a Dilithium secret key
 */
size_t pqc_dilithium_secret_key_size(pqc_dilithium_level_t level) {
    switch (level) {
        case PQC_DILITHIUM_2:
            return PQC_DILITHIUM_2_SECRET_KEY_SIZE;
        case PQC_DILITHIUM_3:
            return PQC_DILITHIUM_3_SECRET_KEY_SIZE;
        case PQC_DILITHIUM_5:
            return PQC_DILITHIUM_5_SECRET_KEY_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the maximum size of a Dilithium signature
 */
size_t pqc_dilithium_signature_size(pqc_dilithium_level_t level) {
    switch (level) {
        case PQC_DILITHIUM_2:
            return PQC_DILITHIUM_2_SIGNATURE_SIZE;
        case PQC_DILITHIUM_3:
            return PQC_DILITHIUM_3_SIGNATURE_SIZE;
        case PQC_DILITHIUM_5:
            return PQC_DILITHIUM_5_SIGNATURE_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a hybrid public key
 */
size_t hybrid_public_key_size(pqc_kyber_level_t kyber_level) {
    switch (kyber_level) {
        case PQC_KYBER_512:
            return HYBRID_KYBER_512_PUBLIC_KEY_SIZE;
        case PQC_KYBER_768:
            return HYBRID_KYBER_768_PUBLIC_KEY_SIZE;
        case PQC_KYBER_1024:
            return HYBRID_KYBER_1024_PUBLIC_KEY_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a hybrid secret key
 */
size_t hybrid_secret_key_size(pqc_kyber_level_t kyber_level) {
    switch (kyber_level) {
        case PQC_KYBER_512:
            return HYBRID_KYBER_512_SECRET_KEY_SIZE;
        case PQC_KYBER_768:
            return HYBRID_KYBER_768_SECRET_KEY_SIZE;
        case PQC_KYBER_1024:
            return HYBRID_KYBER_1024_SECRET_KEY_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a hybrid ciphertext
 */
size_t hybrid_ciphertext_size(pqc_kyber_level_t kyber_level) {
    switch (kyber_level) {
        case PQC_KYBER_512:
            return HYBRID_KYBER_512_CIPHERTEXT_SIZE;
        case PQC_KYBER_768:
            return HYBRID_KYBER_768_CIPHERTEXT_SIZE;
        case PQC_KYBER_1024:
            return HYBRID_KYBER_1024_CIPHERTEXT_SIZE;
        default:
            return 0;
    }
}

/**
 * @brief Get the size of a hybrid shared secret
 */
size_t hybrid_shared_secret_size(pqc_kyber_level_t kyber_level) {
    switch (kyber_level) {
        case PQC_KYBER_512:
            return HYBRID_KYBER_512_SHARED_SECRET_SIZE;
        case PQC_KYBER_768:
            return HYBRID_KYBER_768_SHARED_SECRET_SIZE;
        case PQC_KYBER_1024:
            return HYBRID_KYBER_1024_SHARED_SECRET_SIZE;
        default:
            return 0;
    }
}

/* ============================================================================
 * ERROR HANDLING
 * ========================================================================== */

/**
 * @brief Get a human-readable error message
 */
const char* pqc_error_string(pqc_result_t result) {
    switch (result) {
        case PQC_SUCCESS:
            return "Success";
        case PQC_ERROR_INVALID_PARAM:
            return "Invalid parameter";
        case PQC_ERROR_INSUFFICIENT_BUFFER:
            return "Insufficient buffer size";
        case PQC_ERROR_VERIFICATION_FAILED:
            return "Verification failed";
        case PQC_ERROR_RNG_FAILED:
            return "Random number generation failed";
        case PQC_ERROR_MEMORY_ALLOCATION:
            return "Memory allocation failed";
        case PQC_ERROR_INTERNAL:
            return "Internal error";
        case PQC_ERROR_NOT_IMPLEMENTED:
            return "Function not implemented";
        default:
            return "Unknown error";
    }
}

/* ============================================================================
 * VALIDATION FUNCTIONS
 * ========================================================================== */

/**
 * @brief Validate Kyber parameters
 */
static bool validate_kyber_params(pqc_kyber_level_t level) {
    return (level >= PQC_KYBER_512 && level <= PQC_KYBER_1024);
}

/**
 * @brief Validate Dilithium parameters
 */
static bool validate_dilithium_params(pqc_dilithium_level_t level) {
    return (level >= PQC_DILITHIUM_2 && level <= PQC_DILITHIUM_5);
}

/**
 * @brief Validate buffer sizes for Kyber operations
 */
static pqc_result_t validate_kyber_buffers(pqc_kyber_level_t level, 
                                          const uint8_t *pk, const uint8_t *sk,
                                          const uint8_t *ct, const uint8_t *ss) {
    if (!validate_kyber_params(level)) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    size_t pk_size = pqc_kyber_public_key_size(level);
    size_t sk_size = pqc_kyber_secret_key_size(level);
    size_t ct_size = pqc_kyber_ciphertext_size(level);
    size_t ss_size = pqc_kyber_shared_secret_size(level);
    
    if (pk && pk_size == 0) return PQC_ERROR_INVALID_PARAM;
    if (sk && sk_size == 0) return PQC_ERROR_INVALID_PARAM;
    if (ct && ct_size == 0) return PQC_ERROR_INVALID_PARAM;
    if (ss && ss_size == 0) return PQC_ERROR_INVALID_PARAM;
    
    return PQC_SUCCESS;
}

/**
 * @brief Validate buffer sizes for Dilithium operations
 */
static pqc_result_t validate_dilithium_buffers(pqc_dilithium_level_t level,
                                              const uint8_t *pk, const uint8_t *sk,
                                              const uint8_t *sig, size_t sig_len) {
    if (!validate_dilithium_params(level)) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    size_t pk_size = pqc_dilithium_public_key_size(level);
    size_t sk_size = pqc_dilithium_secret_key_size(level);
    size_t max_sig_size = pqc_dilithium_signature_size(level);
    
    if (pk && pk_size == 0) return PQC_ERROR_INVALID_PARAM;
    if (sk && sk_size == 0) return PQC_ERROR_INVALID_PARAM;
    if (sig && sig_len > max_sig_size) return PQC_ERROR_INSUFFICIENT_BUFFER;
    
    return PQC_SUCCESS;
}

/* ============================================================================
 * WRAPPER FUNCTIONS WITH VALIDATION
 * ========================================================================== */

/**
 * @brief Generate a Kyber key pair (with validation)
 */
pqc_result_t pqc_kem_keypair_safe(uint8_t *pk, uint8_t *sk, pqc_kyber_level_t level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    pqc_result_t result = validate_kyber_buffers(level, pk, sk, NULL, NULL);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    return secure_kyber_keypair(pk, sk, level);
}

/**
 * @brief Kyber encapsulation (with validation)
 */
pqc_result_t pqc_kem_enc_safe(uint8_t *ct, uint8_t *ss, const uint8_t *pk, pqc_kyber_level_t level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    pqc_result_t result = validate_kyber_buffers(level, pk, NULL, ct, ss);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    return secure_kyber_encapsulate(ct, ss, pk, level);
}

/**
 * @brief Kyber decapsulation (with validation)
 */
pqc_result_t pqc_kem_dec_safe(uint8_t *ss, const uint8_t *ct, const uint8_t *sk, pqc_kyber_level_t level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    pqc_result_t result = validate_kyber_buffers(level, NULL, sk, ct, ss);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    return secure_kyber_decapsulate(ss, ct, sk, level);
}

/**
 * @brief Generate a Dilithium key pair (with validation)
 */
pqc_result_t pqc_sign_keypair_safe(uint8_t *pk, uint8_t *sk, pqc_dilithium_level_t level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    pqc_result_t result = validate_dilithium_buffers(level, pk, sk, NULL, 0);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    return secure_dilithium_keypair(pk, sk, level);
}

/**
 * @brief Sign a message using Dilithium (with validation)
 */
pqc_result_t pqc_sign_safe(uint8_t *sig, size_t *sig_len, const uint8_t *msg, 
                           size_t msg_len, const uint8_t *sk, pqc_dilithium_level_t level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    if (!msg || msg_len == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    pqc_result_t result = validate_dilithium_buffers(level, NULL, sk, sig, 0);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    return secure_dilithium_sign(sig, sig_len, msg, msg_len, sk, level);
}

/**
 * @brief Verify a Dilithium signature (with validation)
 */
pqc_result_t pqc_verify_safe(const uint8_t *sig, size_t sig_len, const uint8_t *msg, 
                             size_t msg_len, const uint8_t *pk, pqc_dilithium_level_t level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    if (!msg || msg_len == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    pqc_result_t result = validate_dilithium_buffers(level, pk, NULL, sig, sig_len);
    if (result != PQC_SUCCESS) {
        return result;
    }
    
    return secure_dilithium_verify(sig, sig_len, msg, msg_len, pk, level);
}

/**
 * @brief Generate hybrid key pair (with validation)
 */
pqc_result_t hybrid_kem_keypair_safe(uint8_t *pk_hybrid, uint8_t *sk_hybrid, pqc_kyber_level_t kyber_level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    if (!validate_kyber_params(kyber_level)) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    size_t pk_size = hybrid_public_key_size(kyber_level);
    size_t sk_size = hybrid_secret_key_size(kyber_level);
    
    if (pk_size == 0 || sk_size == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    return secure_hybrid_keypair(pk_hybrid, sk_hybrid, kyber_level);
}

/**
 * @brief Hybrid KEM encapsulation (with validation)
 */
pqc_result_t hybrid_kem_enc_safe(uint8_t *ct_hybrid, uint8_t *ss_hybrid, 
                                 const uint8_t *pk_hybrid, pqc_kyber_level_t kyber_level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    if (!validate_kyber_params(kyber_level)) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    size_t pk_size = hybrid_public_key_size(kyber_level);
    size_t ct_size = hybrid_ciphertext_size(kyber_level);
    size_t ss_size = hybrid_shared_secret_size(kyber_level);
    
    if (pk_size == 0 || ct_size == 0 || ss_size == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    return secure_hybrid_encapsulate(ct_hybrid, ss_hybrid, pk_hybrid, kyber_level);
}

/**
 * @brief Hybrid KEM decapsulation (with validation)
 */
pqc_result_t hybrid_kem_dec_safe(uint8_t *ss_hybrid, const uint8_t *ct_hybrid, 
                                 const uint8_t *sk_hybrid, pqc_kyber_level_t kyber_level) {
    if (!g_pqc_initialized) {
        pqc_result_t result = pqc_init();
        if (result != PQC_SUCCESS) {
            return result;
        }
    }
    
    if (!validate_kyber_params(kyber_level)) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    size_t sk_size = hybrid_secret_key_size(kyber_level);
    size_t ct_size = hybrid_ciphertext_size(kyber_level);
    size_t ss_size = hybrid_shared_secret_size(kyber_level);
    
    if (sk_size == 0 || ct_size == 0 || ss_size == 0) {
        return PQC_ERROR_INVALID_PARAM;
    }
    
    return secure_hybrid_decapsulate(ss_hybrid, ct_hybrid, sk_hybrid, kyber_level);
}
