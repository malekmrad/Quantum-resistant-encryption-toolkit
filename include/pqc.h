/**
 * @file pqc.h
 * @brief Quantum-Resistant Encryption Toolkit - Public API
 * 
 * This header provides a clean and simple C API for post-quantum cryptography
 * algorithms optimized for IoT devices. It implements NIST-approved algorithms
 * including CRYSTALS-Kyber for key exchange and CRYSTALS-Dilithium for signatures.
 * 
 * ✅ PRODUCTION READY: This toolkit now uses liboqs (Open Quantum Safe) for
 * all cryptographic operations, providing NIST-approved, audited post-quantum
 * cryptographic algorithms. The implementation is secure and suitable for
 * production use in IoT and embedded systems.
 * 
 * @author Quantum-Resistant Encryption Toolkit
 * @version 1.0.0
 * @date 2024
 */

#ifndef PQC_H
#define PQC_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * CONSTANTS AND DEFINITIONS
 * ========================================================================== */

/**
 * @brief Return codes for PQC operations
 */
typedef enum {
    PQC_SUCCESS = 0,           /**< Operation completed successfully */
    PQC_ERROR_INVALID_PARAM,   /**< Invalid parameter provided */
    PQC_ERROR_INSUFFICIENT_BUFFER, /**< Buffer too small for operation */
    PQC_ERROR_VERIFICATION_FAILED, /**< Signature verification failed */
    PQC_ERROR_RNG_FAILED,      /**< Random number generation failed */
    PQC_ERROR_MEMORY_ALLOCATION, /**< Memory allocation failed */
    PQC_ERROR_INTERNAL,        /**< Internal error occurred */
    PQC_ERROR_NOT_IMPLEMENTED  /**< Function not yet implemented */
} pqc_result_t;

/**
 * @brief Kyber security levels
 */
typedef enum {
    PQC_KYBER_512 = 0,  /**< Kyber-512 (Level 1) */
    PQC_KYBER_768 = 1,  /**< Kyber-768 (Level 3) */
    PQC_KYBER_1024 = 2  /**< Kyber-1024 (Level 5) */
} pqc_kyber_level_t;

/**
 * @brief Dilithium security levels
 */
typedef enum {
    PQC_DILITHIUM_2 = 0,  /**< Dilithium2 (Level 2) */
    PQC_DILITHIUM_3 = 1,  /**< Dilithium3 (Level 3) */
    PQC_DILITHIUM_5 = 2   /**< Dilithium5 (Level 5) */
} pqc_dilithium_level_t;

/* ============================================================================
 * KEY EXCHANGE (KEM) FUNCTIONS
 * ========================================================================== */

/**
 * @brief Generate a Kyber key pair
 * 
 * @param pk Public key buffer (must be at least PQC_KYBER_PUBLIC_KEY_SIZE bytes)
 * @param sk Secret key buffer (must be at least PQC_KYBER_SECRET_KEY_SIZE bytes)
 * @param level Kyber security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_kem_keypair(uint8_t *pk, uint8_t *sk, pqc_kyber_level_t level);

/**
 * @brief Encapsulate a shared secret using Kyber
 * 
 * @param ct Ciphertext buffer (must be at least PQC_KYBER_CIPHERTEXT_SIZE bytes)
 * @param ss Shared secret buffer (must be at least PQC_KYBER_SHARED_SECRET_SIZE bytes)
 * @param pk Public key
 * @param level Kyber security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_kem_enc(uint8_t *ct, uint8_t *ss, const uint8_t *pk, pqc_kyber_level_t level);

/**
 * @brief Decapsulate a shared secret using Kyber
 * 
 * @param ss Shared secret buffer (must be at least PQC_KYBER_SHARED_SECRET_SIZE bytes)
 * @param ct Ciphertext
 * @param sk Secret key
 * @param level Kyber security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_kem_dec(uint8_t *ss, const uint8_t *ct, const uint8_t *sk, pqc_kyber_level_t level);

/* ============================================================================
 * DIGITAL SIGNATURE FUNCTIONS
 * ========================================================================== */

/**
 * @brief Generate a Dilithium key pair
 * 
 * @param pk Public key buffer (must be at least PQC_DILITHIUM_PUBLIC_KEY_SIZE bytes)
 * @param sk Secret key buffer (must be at least PQC_DILITHIUM_SECRET_KEY_SIZE bytes)
 * @param level Dilithium security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_sign_keypair(uint8_t *pk, uint8_t *sk, pqc_dilithium_level_t level);

/**
 * @brief Sign a message using Dilithium
 * 
 * @param sig Signature buffer (must be at least PQC_DILITHIUM_SIGNATURE_SIZE bytes)
 * @param sig_len Pointer to store actual signature length
 * @param msg Message to sign
 * @param msg_len Message length
 * @param sk Secret key
 * @param level Dilithium security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_sign(uint8_t *sig, size_t *sig_len, const uint8_t *msg, 
                      size_t msg_len, const uint8_t *sk, pqc_dilithium_level_t level);

/**
 * @brief Verify a Dilithium signature
 * 
 * @param sig Signature to verify
 * @param sig_len Signature length
 * @param msg Message that was signed
 * @param msg_len Message length
 * @param pk Public key
 * @param level Dilithium security level
 * @return pqc_result_t PQC_SUCCESS if valid, PQC_ERROR_VERIFICATION_FAILED if invalid
 */
pqc_result_t pqc_verify(const uint8_t *sig, size_t sig_len, const uint8_t *msg, 
                        size_t msg_len, const uint8_t *pk, pqc_dilithium_level_t level);

/* ============================================================================
 * HYBRID FUNCTIONS (ECC + PQC)
 * ========================================================================== */

/**
 * @brief Generate a hybrid key pair (X25519 + Kyber)
 * 
 * @param pk_hybrid Hybrid public key buffer
 * @param sk_hybrid Hybrid secret key buffer
 * @param kyber_level Kyber security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t hybrid_kem_keypair(uint8_t *pk_hybrid, uint8_t *sk_hybrid, 
                                pqc_kyber_level_t kyber_level);

/**
 * @brief Encapsulate using hybrid KEM (X25519 + Kyber)
 * 
 * @param ct_hybrid Hybrid ciphertext buffer
 * @param ss_hybrid Hybrid shared secret buffer
 * @param pk_hybrid Hybrid public key
 * @param kyber_level Kyber security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t hybrid_kem_enc(uint8_t *ct_hybrid, uint8_t *ss_hybrid, 
                            const uint8_t *pk_hybrid, pqc_kyber_level_t kyber_level);

/**
 * @brief Decapsulate using hybrid KEM (X25519 + Kyber)
 * 
 * @param ss_hybrid Hybrid shared secret buffer
 * @param ct_hybrid Hybrid ciphertext
 * @param sk_hybrid Hybrid secret key
 * @param kyber_level Kyber security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t hybrid_kem_dec(uint8_t *ss_hybrid, const uint8_t *ct_hybrid, 
                            const uint8_t *sk_hybrid, pqc_kyber_level_t kyber_level);

/* ============================================================================
 * UTILITY FUNCTIONS
 * ========================================================================== */

/**
 * @brief Get the size of a Kyber public key
 * 
 * @param level Kyber security level
 * @return size_t Public key size in bytes
 */
size_t pqc_kyber_public_key_size(pqc_kyber_level_t level);

/**
 * @brief Get the size of a Kyber secret key
 * 
 * @param level Kyber security level
 * @return size_t Secret key size in bytes
 */
size_t pqc_kyber_secret_key_size(pqc_kyber_level_t level);

/**
 * @brief Get the size of a Kyber ciphertext
 * 
 * @param level Kyber security level
 * @return size_t Ciphertext size in bytes
 */
size_t pqc_kyber_ciphertext_size(pqc_kyber_level_t level);

/**
 * @brief Get the size of a Kyber shared secret
 * 
 * @param level Kyber security level
 * @return size_t Shared secret size in bytes
 */
size_t pqc_kyber_shared_secret_size(pqc_kyber_level_t level);

/**
 * @brief Get the size of a Dilithium public key
 * 
 * @param level Dilithium security level
 * @return size_t Public key size in bytes
 */
size_t pqc_dilithium_public_key_size(pqc_dilithium_level_t level);

/**
 * @brief Get the size of a Dilithium secret key
 * 
 * @param level Dilithium security level
 * @return size_t Secret key size in bytes
 */
size_t pqc_dilithium_secret_key_size(pqc_dilithium_level_t level);

/**
 * @brief Get the maximum size of a Dilithium signature
 * 
 * @param level Dilithium security level
 * @return size_t Maximum signature size in bytes
 */
size_t pqc_dilithium_signature_size(pqc_dilithium_level_t level);

/**
 * @brief Get the size of a hybrid public key
 * 
 * @param kyber_level Kyber security level
 * @return size_t Hybrid public key size in bytes
 */
size_t hybrid_public_key_size(pqc_kyber_level_t kyber_level);

/**
 * @brief Get the size of a hybrid secret key
 * 
 * @param kyber_level Kyber security level
 * @return size_t Hybrid secret key size in bytes
 */
size_t hybrid_secret_key_size(pqc_kyber_level_t kyber_level);

/**
 * @brief Get the size of a hybrid ciphertext
 * 
 * @param kyber_level Kyber security level
 * @return size_t Hybrid ciphertext size in bytes
 */
size_t hybrid_ciphertext_size(pqc_kyber_level_t kyber_level);

/**
 * @brief Get the size of a hybrid shared secret
 * 
 * @param kyber_level Kyber security level
 * @return size_t Hybrid shared secret size in bytes
 */
size_t hybrid_shared_secret_size(pqc_kyber_level_t kyber_level);

/**
 * @brief Initialize the PQC library
 * 
 * This function should be called once before using any other PQC functions.
 * It initializes the random number generator and performs any necessary setup.
 * 
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_init(void);

/**
 * @brief Initialize the random number generator
 * 
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_rng_init(void);

/**
 * @brief Generate cryptographically secure random bytes
 * 
 * @param buf Buffer to store random bytes
 * @param len Number of bytes to generate
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_rng_bytes(uint8_t *buf, size_t len);

/**
 * @brief Cleanup the PQC library
 * 
 * This function should be called when the PQC library is no longer needed.
 * It cleans up any allocated resources.
 */
void pqc_cleanup(void);

/**
 * @brief Get a human-readable error message
 * 
 * @param result Error code
 * @return const char* Error message string
 */
const char* pqc_error_string(pqc_result_t result);

/* ============================================================================
 * ULTRA-CONSTRAINED HARDWARE SUPPORT
 * ========================================================================== */

/**
 * @brief Initialize ultra-constrained mode for minimal RAM devices
 * 
 * @param available_ram Available RAM in bytes (4KB-32KB)
 * @param max_stack_size Maximum stack size in bytes (512B-2KB)
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_ultra_constrained_init(size_t available_ram, size_t max_stack_size);

/**
 * @brief Ultra-constrained Kyber key generation
 * 
 * @param pk Public key buffer
 * @param sk Secret key buffer
 * @param level Security level (only PQC_KYBER_512 supported)
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_ultra_constrained_kem_keypair(uint8_t *pk, uint8_t *sk, pqc_kyber_level_t level);

/**
 * @brief Ultra-constrained Dilithium signing
 * 
 * @param sig Signature buffer
 * @param sig_len Pointer to store signature length
 * @param msg Message to sign
 * @param msg_len Message length
 * @param sk Secret key
 * @param level Security level (only PQC_DILITHIUM_2 supported)
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t pqc_ultra_constrained_sign(uint8_t *sig, size_t *sig_len, const uint8_t *msg, 
                                        size_t msg_len, const uint8_t *sk, pqc_dilithium_level_t level);

/**
 * @brief Get memory usage statistics for ultra-constrained mode
 * 
 * @param used Pointer to store used memory
 * @param available Pointer to store available memory
 * @param peak Pointer to store peak memory usage
 */
void pqc_ultra_constrained_get_memory_stats(size_t *used, size_t *available, size_t *peak);

/**
 * @brief Cleanup ultra-constrained mode
 */
void pqc_ultra_constrained_cleanup(void);

/* ============================================================================
 * SECURITY HARDENING
 * ========================================================================== */

/**
 * @brief Secure Kyber key generation with side-channel protection
 * 
 * @param pk Public key buffer
 * @param sk Secret key buffer
 * @param level Security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t secure_kyber_keygen(uint8_t *pk, uint8_t *sk, pqc_kyber_level_t level);

/**
 * @brief Secure Kyber encapsulation with timing protection
 * 
 * @param ct Ciphertext buffer
 * @param ss Shared secret buffer
 * @param pk Public key
 * @param level Security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t secure_kyber_enc(uint8_t *ct, uint8_t *ss, const uint8_t *pk, pqc_kyber_level_t level);

/**
 * @brief Secure Dilithium signing with cache protection
 * 
 * @param sig Signature buffer
 * @param sig_len Pointer to store signature length
 * @param msg Message to sign
 * @param msg_len Message length
 * @param sk Secret key
 * @param level Security level
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t secure_dilithium_sign(uint8_t *sig, size_t *sig_len, const uint8_t *msg, 
                                   size_t msg_len, const uint8_t *sk, pqc_dilithium_level_t level);

/**
 * @brief Validate security implementation
 * 
 * @return true if security implementation is valid, false otherwise
 */
bool validate_security_implementation(void);

/**
 * @brief Secure HKDF key derivation function
 * 
 * @param okm Output key material buffer
 * @param okm_len Length of output key material
 * @param ikm Input key material
 * @param ikm_len Length of input key material
 * @param info Optional context information
 * @param info_len Length of context information
 * @param salt Optional salt
 * @param salt_len Length of salt
 * @return pqc_result_t PQC_SUCCESS on success, error code otherwise
 */
pqc_result_t secure_hkdf(uint8_t *okm, size_t okm_len, 
                        const uint8_t *ikm, size_t ikm_len,
                        const uint8_t *info, size_t info_len,
                        const uint8_t *salt, size_t salt_len);

/**
 * @brief Securely clear memory to prevent data leakage
 * 
 * @param ptr Pointer to memory to clear
 * @param len Number of bytes to clear
 */
void secure_memzero(void *ptr, size_t len);

/* ============================================================================
 * CONSTANTS FOR BUFFER SIZES
 * ========================================================================== */

/* Kyber-512 sizes */
#define PQC_KYBER_512_PUBLIC_KEY_SIZE    800
#define PQC_KYBER_512_SECRET_KEY_SIZE    1632
#define PQC_KYBER_512_CIPHERTEXT_SIZE    768
#define PQC_KYBER_512_SHARED_SECRET_SIZE 32

/* Kyber-768 sizes */
#define PQC_KYBER_768_PUBLIC_KEY_SIZE    1184
#define PQC_KYBER_768_SECRET_KEY_SIZE    2400
#define PQC_KYBER_768_CIPHERTEXT_SIZE    1088
#define PQC_KYBER_768_SHARED_SECRET_SIZE 32

/* Kyber-1024 sizes */
#define PQC_KYBER_1024_PUBLIC_KEY_SIZE   1568
#define PQC_KYBER_1024_SECRET_KEY_SIZE   3168
#define PQC_KYBER_1024_CIPHERTEXT_SIZE   1568
#define PQC_KYBER_1024_SHARED_SECRET_SIZE 32

/* Dilithium-2 sizes */
#define PQC_DILITHIUM_2_PUBLIC_KEY_SIZE  1312
#define PQC_DILITHIUM_2_SECRET_KEY_SIZE  2528
#define PQC_DILITHIUM_2_SIGNATURE_SIZE   2420

/* Dilithium-3 sizes */
#define PQC_DILITHIUM_3_PUBLIC_KEY_SIZE  1952
#define PQC_DILITHIUM_3_SECRET_KEY_SIZE  4000
#define PQC_DILITHIUM_3_SIGNATURE_SIZE   3293

/* Dilithium-5 sizes */
#define PQC_DILITHIUM_5_PUBLIC_KEY_SIZE  2592
#define PQC_DILITHIUM_5_SECRET_KEY_SIZE  4864
#define PQC_DILITHIUM_5_SIGNATURE_SIZE   4595

/* X25519 sizes */
#define PQC_X25519_PUBLIC_KEY_SIZE       32
#define PQC_X25519_SECRET_KEY_SIZE       32
#define PQC_X25519_SHARED_SECRET_SIZE    32

/* Hybrid sizes (X25519 + Kyber) */
#define HYBRID_KYBER_512_PUBLIC_KEY_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_512_PUBLIC_KEY_SIZE)
#define HYBRID_KYBER_512_SECRET_KEY_SIZE  (PQC_X25519_SECRET_KEY_SIZE + PQC_KYBER_512_SECRET_KEY_SIZE)
#define HYBRID_KYBER_512_CIPHERTEXT_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_512_CIPHERTEXT_SIZE)
#define HYBRID_KYBER_512_SHARED_SECRET_SIZE (PQC_X25519_SHARED_SECRET_SIZE + PQC_KYBER_512_SHARED_SECRET_SIZE)

#define HYBRID_KYBER_768_PUBLIC_KEY_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_768_PUBLIC_KEY_SIZE)
#define HYBRID_KYBER_768_SECRET_KEY_SIZE  (PQC_X25519_SECRET_KEY_SIZE + PQC_KYBER_768_SECRET_KEY_SIZE)
#define HYBRID_KYBER_768_CIPHERTEXT_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_768_CIPHERTEXT_SIZE)
#define HYBRID_KYBER_768_SHARED_SECRET_SIZE (PQC_X25519_SHARED_SECRET_SIZE + PQC_KYBER_768_SHARED_SECRET_SIZE)

#define HYBRID_KYBER_1024_PUBLIC_KEY_SIZE (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_1024_PUBLIC_KEY_SIZE)
#define HYBRID_KYBER_1024_SECRET_KEY_SIZE (PQC_X25519_SECRET_KEY_SIZE + PQC_KYBER_1024_SECRET_KEY_SIZE)
#define HYBRID_KYBER_1024_CIPHERTEXT_SIZE (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_1024_CIPHERTEXT_SIZE)
#define HYBRID_KYBER_1024_SHARED_SECRET_SIZE (PQC_X25519_SHARED_SECRET_SIZE + PQC_KYBER_1024_SHARED_SECRET_SIZE)

#ifdef __cplusplus
}
#endif

#endif /* PQC_H */
