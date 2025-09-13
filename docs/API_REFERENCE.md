# API Reference

This document provides a comprehensive reference for the Quantum-Resistant Encryption Toolkit API.

## Table of Contents

- [Constants and Types](#constants-and-types)
- [Error Handling](#error-handling)
- [Initialization](#initialization)
- [Key Exchange (KEM)](#key-exchange-kem)
- [Digital Signatures](#digital-signatures)
- [Hybrid Mode](#hybrid-mode)
- [Utility Functions](#utility-functions)
- [Size Constants](#size-constants)

## Constants and Types

### Security Levels

```c
typedef enum {
    PQC_KYBER_512 = 0,  // NIST Level 1
    PQC_KYBER_768 = 1,  // NIST Level 3
    PQC_KYBER_1024 = 2  // NIST Level 5
} pqc_kyber_level_t;

typedef enum {
    PQC_DILITHIUM_2 = 0,  // NIST Level 2
    PQC_DILITHIUM_3 = 1,  // NIST Level 3
    PQC_DILITHIUM_5 = 2   // NIST Level 5
} pqc_dilithium_level_t;
```

### Return Codes

```c
typedef enum {
    PQC_SUCCESS = 0,                    // Operation successful
    PQC_ERROR_INVALID_PARAM,            // Invalid parameter
    PQC_ERROR_INSUFFICIENT_BUFFER,      // Buffer too small
    PQC_ERROR_VERIFICATION_FAILED,      // Signature verification failed
    PQC_ERROR_RNG_FAILED,               // Random number generation failed
    PQC_ERROR_MEMORY_ALLOCATION,        // Memory allocation failed
    PQC_ERROR_INTERNAL,                 // Internal error
    PQC_ERROR_NOT_IMPLEMENTED           // Function not implemented
} pqc_result_t;
```

## Error Handling

### Get Error String

```c
const char* pqc_error_string(pqc_result_t result);
```

**Description**: Returns a human-readable error message for the given error code.

**Parameters**:
- `result`: Error code to convert to string

**Returns**: Pointer to error message string

**Example**:
```c
pqc_result_t result = pqc_kem_keypair(pk, sk, PQC_KYBER_768);
if (result != PQC_SUCCESS) {
    printf("Error: %s\n", pqc_error_string(result));
}
```

## Initialization

### Initialize Library

```c
pqc_result_t pqc_init(void);
```

**Description**: Initializes the PQC library. Must be called before using any other functions.

**Returns**: 
- `PQC_SUCCESS`: Initialization successful
- `PQC_ERROR_RNG_FAILED`: Random number generator initialization failed
- `PQC_ERROR_MEMORY_ALLOCATION`: Memory allocation failed

**Example**:
```c
pqc_result_t result = pqc_init();
if (result != PQC_SUCCESS) {
    printf("Failed to initialize PQC library: %s\n", pqc_error_string(result));
    return 1;
}
```

### Cleanup Library

```c
void pqc_cleanup(void);
```

**Description**: Cleans up resources allocated by the PQC library. Should be called when the library is no longer needed.

**Example**:
```c
pqc_cleanup();
```

## Key Exchange (KEM)

### Generate Key Pair

```c
pqc_result_t pqc_kem_keypair(uint8_t *pk, uint8_t *sk, pqc_kyber_level_t level);
```

**Description**: Generates a Kyber key pair for the specified security level.

**Parameters**:
- `pk`: Buffer to store public key (must be at least `pqc_kyber_public_key_size(level)` bytes)
- `sk`: Buffer to store secret key (must be at least `pqc_kyber_secret_key_size(level)` bytes)
- `level`: Security level (PQC_KYBER_512, PQC_KYBER_768, or PQC_KYBER_1024)

**Returns**:
- `PQC_SUCCESS`: Key generation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters
- `PQC_ERROR_RNG_FAILED`: Random number generation failed

**Example**:
```c
uint8_t pk[PQC_KYBER_768_PUBLIC_KEY_SIZE];
uint8_t sk[PQC_KYBER_768_SECRET_KEY_SIZE];
pqc_result_t result = pqc_kem_keypair(pk, sk, PQC_KYBER_768);
```

### Encapsulate Shared Secret

```c
pqc_result_t pqc_kem_enc(uint8_t *ct, uint8_t *ss, const uint8_t *pk, pqc_kyber_level_t level);
```

**Description**: Encapsulates a shared secret using the public key.

**Parameters**:
- `ct`: Buffer to store ciphertext (must be at least `pqc_kyber_ciphertext_size(level)` bytes)
- `ss`: Buffer to store shared secret (must be at least `pqc_kyber_shared_secret_size(level)` bytes)
- `pk`: Public key
- `level`: Security level

**Returns**:
- `PQC_SUCCESS`: Encapsulation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters
- `PQC_ERROR_RNG_FAILED`: Random number generation failed

**Example**:
```c
uint8_t ct[PQC_KYBER_768_CIPHERTEXT_SIZE];
uint8_t ss[PQC_KYBER_768_SHARED_SECRET_SIZE];
pqc_result_t result = pqc_kem_enc(ct, ss, pk, PQC_KYBER_768);
```

### Decapsulate Shared Secret

```c
pqc_result_t pqc_kem_dec(uint8_t *ss, const uint8_t *ct, const uint8_t *sk, pqc_kyber_level_t level);
```

**Description**: Decapsulates a shared secret using the secret key.

**Parameters**:
- `ss`: Buffer to store shared secret (must be at least `pqc_kyber_shared_secret_size(level)` bytes)
- `ct`: Ciphertext
- `sk`: Secret key
- `level`: Security level

**Returns**:
- `PQC_SUCCESS`: Decapsulation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters

**Example**:
```c
uint8_t ss[PQC_KYBER_768_SHARED_SECRET_SIZE];
pqc_result_t result = pqc_kem_dec(ss, ct, sk, PQC_KYBER_768);
```

## Digital Signatures

### Generate Signature Key Pair

```c
pqc_result_t pqc_sign_keypair(uint8_t *pk, uint8_t *sk, pqc_dilithium_level_t level);
```

**Description**: Generates a Dilithium key pair for the specified security level.

**Parameters**:
- `pk`: Buffer to store public key (must be at least `pqc_dilithium_public_key_size(level)` bytes)
- `sk`: Buffer to store secret key (must be at least `pqc_dilithium_secret_key_size(level)` bytes)
- `level`: Security level (PQC_DILITHIUM_2, PQC_DILITHIUM_3, or PQC_DILITHIUM_5)

**Returns**:
- `PQC_SUCCESS`: Key generation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters
- `PQC_ERROR_RNG_FAILED`: Random number generation failed

**Example**:
```c
uint8_t pk[PQC_DILITHIUM_3_PUBLIC_KEY_SIZE];
uint8_t sk[PQC_DILITHIUM_3_SECRET_KEY_SIZE];
pqc_result_t result = pqc_sign_keypair(pk, sk, PQC_DILITHIUM_3);
```

### Sign Message

```c
pqc_result_t pqc_sign(uint8_t *sig, size_t *sig_len, const uint8_t *msg, 
                      size_t msg_len, const uint8_t *sk, pqc_dilithium_level_t level);
```

**Description**: Signs a message using the secret key.

**Parameters**:
- `sig`: Buffer to store signature (must be at least `pqc_dilithium_signature_size(level)` bytes)
- `sig_len`: Pointer to store actual signature length
- `msg`: Message to sign
- `msg_len`: Message length in bytes
- `sk`: Secret key
- `level`: Security level

**Returns**:
- `PQC_SUCCESS`: Signing successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters
- `PQC_ERROR_RNG_FAILED`: Random number generation failed

**Example**:
```c
const char *message = "Hello, world!";
uint8_t sig[PQC_DILITHIUM_3_SIGNATURE_SIZE];
size_t sig_len;
pqc_result_t result = pqc_sign(sig, &sig_len, (const uint8_t*)message, 
                               strlen(message), sk, PQC_DILITHIUM_3);
```

### Verify Signature

```c
pqc_result_t pqc_verify(const uint8_t *sig, size_t sig_len, const uint8_t *msg, 
                        size_t msg_len, const uint8_t *pk, pqc_dilithium_level_t level);
```

**Description**: Verifies a signature against a message and public key.

**Parameters**:
- `sig`: Signature to verify
- `sig_len`: Signature length in bytes
- `msg`: Message that was signed
- `msg_len`: Message length in bytes
- `pk`: Public key
- `level`: Security level

**Returns**:
- `PQC_SUCCESS`: Signature is valid
- `PQC_ERROR_VERIFICATION_FAILED`: Signature verification failed
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters

**Example**:
```c
pqc_result_t result = pqc_verify(sig, sig_len, (const uint8_t*)message, 
                                 strlen(message), pk, PQC_DILITHIUM_3);
if (result == PQC_SUCCESS) {
    printf("Signature is valid!\n");
} else {
    printf("Signature verification failed!\n");
}
```

## Hybrid Mode

### Generate Hybrid Key Pair

```c
pqc_result_t hybrid_kem_keypair(uint8_t *pk_hybrid, uint8_t *sk_hybrid, pqc_kyber_level_t kyber_level);
```

**Description**: Generates a hybrid key pair combining X25519 and Kyber.

**Parameters**:
- `pk_hybrid`: Buffer to store hybrid public key
- `sk_hybrid`: Buffer to store hybrid secret key
- `kyber_level`: Kyber security level

**Returns**:
- `PQC_SUCCESS`: Key generation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters
- `PQC_ERROR_RNG_FAILED`: Random number generation failed

**Example**:
```c
uint8_t pk_hybrid[HYBRID_KYBER_768_PUBLIC_KEY_SIZE];
uint8_t sk_hybrid[HYBRID_KYBER_768_SECRET_KEY_SIZE];
pqc_result_t result = hybrid_kem_keypair(pk_hybrid, sk_hybrid, PQC_KYBER_768);
```

### Hybrid Encapsulation

```c
pqc_result_t hybrid_kem_enc(uint8_t *ct_hybrid, uint8_t *ss_hybrid, 
                            const uint8_t *pk_hybrid, pqc_kyber_level_t kyber_level);
```

**Description**: Encapsulates a shared secret using hybrid KEM.

**Parameters**:
- `ct_hybrid`: Buffer to store hybrid ciphertext
- `ss_hybrid`: Buffer to store hybrid shared secret
- `pk_hybrid`: Hybrid public key
- `kyber_level`: Kyber security level

**Returns**:
- `PQC_SUCCESS`: Encapsulation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters
- `PQC_ERROR_RNG_FAILED`: Random number generation failed

### Hybrid Decapsulation

```c
pqc_result_t hybrid_kem_dec(uint8_t *ss_hybrid, const uint8_t *ct_hybrid, 
                            const uint8_t *sk_hybrid, pqc_kyber_level_t kyber_level);
```

**Description**: Decapsulates a shared secret using hybrid KEM.

**Parameters**:
- `ss_hybrid`: Buffer to store hybrid shared secret
- `ct_hybrid`: Hybrid ciphertext
- `sk_hybrid`: Hybrid secret key
- `kyber_level`: Kyber security level

**Returns**:
- `PQC_SUCCESS`: Decapsulation successful
- `PQC_ERROR_INVALID_PARAM`: Invalid parameters

## Utility Functions

### Kyber Size Queries

```c
size_t pqc_kyber_public_key_size(pqc_kyber_level_t level);
size_t pqc_kyber_secret_key_size(pqc_kyber_level_t level);
size_t pqc_kyber_ciphertext_size(pqc_kyber_level_t level);
size_t pqc_kyber_shared_secret_size(pqc_kyber_level_t level);
```

**Description**: Returns the size in bytes for Kyber objects at the specified security level.

**Parameters**:
- `level`: Security level

**Returns**: Size in bytes

**Example**:
```c
size_t pk_size = pqc_kyber_public_key_size(PQC_KYBER_768);
uint8_t *pk = malloc(pk_size);
```

### Dilithium Size Queries

```c
size_t pqc_dilithium_public_key_size(pqc_dilithium_level_t level);
size_t pqc_dilithium_secret_key_size(pqc_dilithium_level_t level);
size_t pqc_dilithium_signature_size(pqc_dilithium_level_t level);
```

**Description**: Returns the size in bytes for Dilithium objects at the specified security level.

**Parameters**:
- `level`: Security level

**Returns**: Size in bytes

### Hybrid Size Queries

```c
size_t hybrid_public_key_size(pqc_kyber_level_t kyber_level);
size_t hybrid_secret_key_size(pqc_kyber_level_t kyber_level);
size_t hybrid_ciphertext_size(pqc_kyber_level_t kyber_level);
size_t hybrid_shared_secret_size(pqc_kyber_level_t kyber_level);
```

**Description**: Returns the size in bytes for hybrid objects at the specified Kyber security level.

**Parameters**:
- `kyber_level`: Kyber security level

**Returns**: Size in bytes

## Size Constants

### Kyber Sizes

```c
// Kyber-512
#define PQC_KYBER_512_PUBLIC_KEY_SIZE    800
#define PQC_KYBER_512_SECRET_KEY_SIZE    1632
#define PQC_KYBER_512_CIPHERTEXT_SIZE    768
#define PQC_KYBER_512_SHARED_SECRET_SIZE 32

// Kyber-768
#define PQC_KYBER_768_PUBLIC_KEY_SIZE    1184
#define PQC_KYBER_768_SECRET_KEY_SIZE    2400
#define PQC_KYBER_768_CIPHERTEXT_SIZE    1088
#define PQC_KYBER_768_SHARED_SECRET_SIZE 32

// Kyber-1024
#define PQC_KYBER_1024_PUBLIC_KEY_SIZE   1568
#define PQC_KYBER_1024_SECRET_KEY_SIZE   3168
#define PQC_KYBER_1024_CIPHERTEXT_SIZE   1568
#define PQC_KYBER_1024_SHARED_SECRET_SIZE 32
```

### Dilithium Sizes

```c
// Dilithium-2
#define PQC_DILITHIUM_2_PUBLIC_KEY_SIZE  1312
#define PQC_DILITHIUM_2_SECRET_KEY_SIZE  2528
#define PQC_DILITHIUM_2_SIGNATURE_SIZE   2420

// Dilithium-3
#define PQC_DILITHIUM_3_PUBLIC_KEY_SIZE  1952
#define PQC_DILITHIUM_3_SECRET_KEY_SIZE  4000
#define PQC_DILITHIUM_3_SIGNATURE_SIZE   3293

// Dilithium-5
#define PQC_DILITHIUM_5_PUBLIC_KEY_SIZE  2592
#define PQC_DILITHIUM_5_SECRET_KEY_SIZE  4864
#define PQC_DILITHIUM_5_SIGNATURE_SIZE   4595
```

### X25519 Sizes

```c
#define PQC_X25519_PUBLIC_KEY_SIZE       32
#define PQC_X25519_SECRET_KEY_SIZE       32
#define PQC_X25519_SHARED_SECRET_SIZE    32
```

### Hybrid Sizes

```c
// Hybrid Kyber-512
#define HYBRID_KYBER_512_PUBLIC_KEY_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_512_PUBLIC_KEY_SIZE)
#define HYBRID_KYBER_512_SECRET_KEY_SIZE  (PQC_X25519_SECRET_KEY_SIZE + PQC_KYBER_512_SECRET_KEY_SIZE)
#define HYBRID_KYBER_512_CIPHERTEXT_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_512_CIPHERTEXT_SIZE)
#define HYBRID_KYBER_512_SHARED_SECRET_SIZE (PQC_X25519_SHARED_SECRET_SIZE + PQC_KYBER_512_SHARED_SECRET_SIZE)

// Hybrid Kyber-768
#define HYBRID_KYBER_768_PUBLIC_KEY_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_768_PUBLIC_KEY_SIZE)
#define HYBRID_KYBER_768_SECRET_KEY_SIZE  (PQC_X25519_SECRET_KEY_SIZE + PQC_KYBER_768_SECRET_KEY_SIZE)
#define HYBRID_KYBER_768_CIPHERTEXT_SIZE  (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_768_CIPHERTEXT_SIZE)
#define HYBRID_KYBER_768_SHARED_SECRET_SIZE (PQC_X25519_SHARED_SECRET_SIZE + PQC_KYBER_768_SHARED_SECRET_SIZE)

// Hybrid Kyber-1024
#define HYBRID_KYBER_1024_PUBLIC_KEY_SIZE (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_1024_PUBLIC_KEY_SIZE)
#define HYBRID_KYBER_1024_SECRET_KEY_SIZE (PQC_X25519_SECRET_KEY_SIZE + PQC_KYBER_1024_SECRET_KEY_SIZE)
#define HYBRID_KYBER_1024_CIPHERTEXT_SIZE (PQC_X25519_PUBLIC_KEY_SIZE + PQC_KYBER_1024_CIPHERTEXT_SIZE)
#define HYBRID_KYBER_1024_SHARED_SECRET_SIZE (PQC_X25519_SHARED_SECRET_SIZE + PQC_KYBER_1024_SHARED_SECRET_SIZE)
```

## Best Practices

### Memory Management

1. **Always check return values**:
   ```c
   pqc_result_t result = pqc_kem_keypair(pk, sk, PQC_KYBER_768);
   if (result != PQC_SUCCESS) {
       // Handle error
   }
   ```

2. **Use size query functions**:
   ```c
   size_t pk_size = pqc_kyber_public_key_size(PQC_KYBER_768);
   uint8_t *pk = malloc(pk_size);
   ```

3. **Clear sensitive data**:
   ```c
   memset(sk, 0, sk_size);
   free(sk);
   ```

### Security Considerations

1. **Use appropriate security levels**:
   - Kyber-768 and Dilithium-3 for most applications
   - Kyber-1024 and Dilithium-5 for high-security requirements

2. **Validate all inputs**:
   ```c
   if (msg == NULL || msg_len == 0) {
       return PQC_ERROR_INVALID_PARAM;
   }
   ```

3. **Use constant-time comparisons**:
   ```c
   if (memcmp(ss1, ss2, ss_size) == 0) {
       // Shared secrets match
   }
   ```

### Performance Optimization

1. **Reuse key pairs** when possible
2. **Use hybrid mode** for backward compatibility
3. **Profile your application** to identify bottlenecks
4. **Consider hardware acceleration** for high-throughput scenarios
