/**
 * @file bench.c
 * @brief Performance Benchmarking Tool
 * 
 * This tool benchmarks the performance of the Quantum-Resistant Encryption Toolkit
 * including CPU cycles, memory usage, latency, and throughput measurements for
 * Kyber KEM, Dilithium signatures, and hybrid operations.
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
#include <sys/time.h>
#include <sys/resource.h>

/* ============================================================================
 * BENCHMARK STRUCTURES
 * ========================================================================== */

typedef struct {
    const char *name;
    uint64_t cycles;
    double time_ms;
    size_t memory_peak;
    size_t memory_current;
} benchmark_result_t;

typedef struct {
    const char *algorithm;
    const char *operation;
    benchmark_result_t *results;
    size_t result_count;
    size_t iterations;
} benchmark_suite_t;

/* ============================================================================
 * TIMING UTILITIES
 * ========================================================================== */

/**
 * @brief Get current time in microseconds
 */
uint64_t get_time_us(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}

/**
 * @brief Get current time in milliseconds
 */
double get_time_ms(void) {
    return get_time_us() / 1000.0;
}

/**
 * @brief Get CPU cycles (if available)
 */
uint64_t get_cpu_cycles(void) {
#ifdef __x86_64__
    uint32_t lo, hi;
    __asm__ __volatile__ ("rdtsc" : "=a" (lo), "=d" (hi));
    return ((uint64_t)hi << 32) | lo;
#elif defined(__aarch64__)
    uint64_t cycles;
    __asm__ __volatile__ ("mrs %0, cntvct_el0" : "=r" (cycles));
    return cycles;
#else
    // Fallback to time-based measurement
    return get_time_us();
#endif
}

/**
 * @brief Get memory usage
 */
size_t get_memory_usage(void) {
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return usage.ru_maxrss * 1024; // Convert to bytes
    }
    return 0;
}

/* ============================================================================
 * BENCHMARK FUNCTIONS
 * ========================================================================== */

/**
 * @brief Benchmark Kyber key generation
 */
benchmark_result_t benchmark_kyber_keygen(pqc_kyber_level_t level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Kyber-512", "Kyber-768", "Kyber-1024"};
    result.name = level_names[level];
    
    size_t pk_size = pqc_kyber_public_key_size(level);
    size_t sk_size = pqc_kyber_secret_key_size(level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    
    if (!pk || !sk) {
        free(pk);
        free(sk);
        return result;
    }
    
    // Warmup
    for (size_t i = 0; i < 10; i++) {
        pqc_kem_keypair(pk, sk, level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        pqc_kem_keypair(pk, sk, level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk);
    free(sk);
    
    return result;
}

/**
 * @brief Benchmark Kyber encapsulation
 */
benchmark_result_t benchmark_kyber_enc(pqc_kyber_level_t level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Kyber-512", "Kyber-768", "Kyber-1024"};
    result.name = level_names[level];
    
    size_t pk_size = pqc_kyber_public_key_size(level);
    size_t sk_size = pqc_kyber_secret_key_size(level);
    size_t ct_size = pqc_kyber_ciphertext_size(level);
    size_t ss_size = pqc_kyber_shared_secret_size(level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    uint8_t *ct = malloc(ct_size);
    uint8_t *ss = malloc(ss_size);
    
    if (!pk || !sk || !ct || !ss) {
        free(pk); free(sk); free(ct); free(ss);
        return result;
    }
    
    // Generate key pair
    pqc_kem_keypair(pk, sk, level);
    
    // Warmup
    for (size_t i = 0; i < 10; i++) {
        pqc_kem_enc(ct, ss, pk, level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        pqc_kem_enc(ct, ss, pk, level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk); free(sk); free(ct); free(ss);
    
    return result;
}

/**
 * @brief Benchmark Kyber decapsulation
 */
benchmark_result_t benchmark_kyber_dec(pqc_kyber_level_t level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Kyber-512", "Kyber-768", "Kyber-1024"};
    result.name = level_names[level];
    
    size_t pk_size = pqc_kyber_public_key_size(level);
    size_t sk_size = pqc_kyber_secret_key_size(level);
    size_t ct_size = pqc_kyber_ciphertext_size(level);
    size_t ss_size = pqc_kyber_shared_secret_size(level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    uint8_t *ct = malloc(ct_size);
    uint8_t *ss = malloc(ss_size);
    
    if (!pk || !sk || !ct || !ss) {
        free(pk); free(sk); free(ct); free(ss);
        return result;
    }
    
    // Generate key pair and ciphertext
    pqc_kem_keypair(pk, sk, level);
    pqc_kem_enc(ct, ss, pk, level);
    
    // Warmup
    for (size_t i = 0; i < 10; i++) {
        pqc_kem_dec(ss, ct, sk, level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        pqc_kem_dec(ss, ct, sk, level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk); free(sk); free(ct); free(ss);
    
    return result;
}

/**
 * @brief Benchmark Dilithium key generation
 */
benchmark_result_t benchmark_dilithium_keygen(pqc_dilithium_level_t level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Dilithium-2", "Dilithium-3", "Dilithium-5"};
    result.name = level_names[level];
    
    size_t pk_size = pqc_dilithium_public_key_size(level);
    size_t sk_size = pqc_dilithium_secret_key_size(level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    
    if (!pk || !sk) {
        free(pk);
        free(sk);
        return result;
    }
    
    // Warmup
    for (size_t i = 0; i < 10; i++) {
        pqc_sign_keypair(pk, sk, level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        pqc_sign_keypair(pk, sk, level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk);
    free(sk);
    
    return result;
}

/**
 * @brief Benchmark Dilithium signing
 */
benchmark_result_t benchmark_dilithium_sign(pqc_dilithium_level_t level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Dilithium-2", "Dilithium-3", "Dilithium-5"};
    result.name = level_names[level];
    
    size_t pk_size = pqc_dilithium_public_key_size(level);
    size_t sk_size = pqc_dilithium_secret_key_size(level);
    size_t sig_size = pqc_dilithium_signature_size(level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    uint8_t *sig = malloc(sig_size);
    uint8_t *msg = malloc(1024);
    
    if (!pk || !sk || !sig || !msg) {
        free(pk); free(sk); free(sig); free(msg);
        return result;
    }
    
    // Generate key pair and message
    pqc_sign_keypair(pk, sk, level);
    memset(msg, 0x42, 1024);
    
    // Warmup
    size_t sig_len;
    for (size_t i = 0; i < 10; i++) {
        pqc_sign(sig, &sig_len, msg, 1024, sk, level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        pqc_sign(sig, &sig_len, msg, 1024, sk, level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk); free(sk); free(sig); free(msg);
    
    return result;
}

/**
 * @brief Benchmark Dilithium verification
 */
benchmark_result_t benchmark_dilithium_verify(pqc_dilithium_level_t level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Dilithium-2", "Dilithium-3", "Dilithium-5"};
    result.name = level_names[level];
    
    size_t pk_size = pqc_dilithium_public_key_size(level);
    size_t sk_size = pqc_dilithium_secret_key_size(level);
    size_t sig_size = pqc_dilithium_signature_size(level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    uint8_t *sig = malloc(sig_size);
    uint8_t *msg = malloc(1024);
    
    if (!pk || !sk || !sig || !msg) {
        free(pk); free(sk); free(sig); free(msg);
        return result;
    }
    
    // Generate key pair, message, and signature
    pqc_sign_keypair(pk, sk, level);
    memset(msg, 0x42, 1024);
    size_t sig_len;
    pqc_sign(sig, &sig_len, msg, 1024, sk, level);
    
    // Warmup
    for (size_t i = 0; i < 10; i++) {
        pqc_verify(sig, sig_len, msg, 1024, pk, level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        pqc_verify(sig, sig_len, msg, 1024, pk, level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk); free(sk); free(sig); free(msg);
    
    return result;
}

/**
 * @brief Benchmark hybrid KEM operations
 */
benchmark_result_t benchmark_hybrid_kem(pqc_kyber_level_t kyber_level, size_t iterations) {
    benchmark_result_t result = {0};
    const char *level_names[] = {"Hybrid-Kyber-512", "Hybrid-Kyber-768", "Hybrid-Kyber-1024"};
    result.name = level_names[kyber_level];
    
    size_t pk_size = hybrid_public_key_size(kyber_level);
    size_t sk_size = hybrid_secret_key_size(kyber_level);
    size_t ct_size = hybrid_ciphertext_size(kyber_level);
    size_t ss_size = hybrid_shared_secret_size(kyber_level);
    
    uint8_t *pk = malloc(pk_size);
    uint8_t *sk = malloc(sk_size);
    uint8_t *ct = malloc(ct_size);
    uint8_t *ss = malloc(ss_size);
    
    if (!pk || !sk || !ct || !ss) {
        free(pk); free(sk); free(ct); free(ss);
        return result;
    }
    
    // Generate key pair
    hybrid_kem_keypair(pk, sk, kyber_level);
    
    // Warmup
    for (size_t i = 0; i < 10; i++) {
        hybrid_kem_enc(ct, ss, pk, kyber_level);
        hybrid_kem_dec(ss, ct, sk, kyber_level);
    }
    
    // Benchmark
    uint64_t start_cycles = get_cpu_cycles();
    double start_time = get_time_ms();
    size_t start_memory = get_memory_usage();
    
    for (size_t i = 0; i < iterations; i++) {
        hybrid_kem_enc(ct, ss, pk, kyber_level);
        hybrid_kem_dec(ss, ct, sk, kyber_level);
    }
    
    uint64_t end_cycles = get_cpu_cycles();
    double end_time = get_time_ms();
    size_t end_memory = get_memory_usage();
    
    result.cycles = (end_cycles - start_cycles) / iterations;
    result.time_ms = (end_time - start_time) / iterations;
    result.memory_peak = end_memory;
    result.memory_current = end_memory - start_memory;
    
    free(pk); free(sk); free(ct); free(ss);
    
    return result;
}

/* ============================================================================
 * REPORTING FUNCTIONS
 * ========================================================================== */

/**
 * @brief Print benchmark results
 */
void print_benchmark_results(const benchmark_result_t *results, size_t count) {
    printf("\n");
    printf("┌─────────────────────────┬──────────────┬──────────────┬──────────────┬──────────────┐\n");
    printf("│ Algorithm               │ Cycles       │ Time (ms)    │ Memory (KB)  │ Peak (KB)    │\n");
    printf("├─────────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┤\n");
    
    for (size_t i = 0; i < count; i++) {
        printf("│ %-23s │ %12lu │ %12.3f │ %12zu │ %12zu │\n",
               results[i].name,
               results[i].cycles,
               results[i].time_ms,
               results[i].memory_current / 1024,
               results[i].memory_peak / 1024);
    }
    
    printf("└─────────────────────────┴──────────────┴──────────────┴──────────────┴──────────────┘\n");
}

/**
 * @brief Print size information
 */
void print_size_info(void) {
    printf("\n=== Key and Signature Sizes ===\n");
    printf("\nKyber KEM:\n");
    printf("  Kyber-512:  PK=%zu, SK=%zu, CT=%zu, SS=%zu bytes\n",
           PQC_KYBER_512_PUBLIC_KEY_SIZE, PQC_KYBER_512_SECRET_KEY_SIZE,
           PQC_KYBER_512_CIPHERTEXT_SIZE, PQC_KYBER_512_SHARED_SECRET_SIZE);
    printf("  Kyber-768:  PK=%zu, SK=%zu, CT=%zu, SS=%zu bytes\n",
           PQC_KYBER_768_PUBLIC_KEY_SIZE, PQC_KYBER_768_SECRET_KEY_SIZE,
           PQC_KYBER_768_CIPHERTEXT_SIZE, PQC_KYBER_768_SHARED_SECRET_SIZE);
    printf("  Kyber-1024: PK=%zu, SK=%zu, CT=%zu, SS=%zu bytes\n",
           PQC_KYBER_1024_PUBLIC_KEY_SIZE, PQC_KYBER_1024_SECRET_KEY_SIZE,
           PQC_KYBER_1024_CIPHERTEXT_SIZE, PQC_KYBER_1024_SHARED_SECRET_SIZE);
    
    printf("\nDilithium Signatures:\n");
    printf("  Dilithium-2: PK=%zu, SK=%zu, SIG=%zu bytes\n",
           PQC_DILITHIUM_2_PUBLIC_KEY_SIZE, PQC_DILITHIUM_2_SECRET_KEY_SIZE,
           PQC_DILITHIUM_2_SIGNATURE_SIZE);
    printf("  Dilithium-3: PK=%zu, SK=%zu, SIG=%zu bytes\n",
           PQC_DILITHIUM_3_PUBLIC_KEY_SIZE, PQC_DILITHIUM_3_SECRET_KEY_SIZE,
           PQC_DILITHIUM_3_SIGNATURE_SIZE);
    printf("  Dilithium-5: PK=%zu, SK=%zu, SIG=%zu bytes\n",
           PQC_DILITHIUM_5_PUBLIC_KEY_SIZE, PQC_DILITHIUM_5_SECRET_KEY_SIZE,
           PQC_DILITHIUM_5_SIGNATURE_SIZE);
    
    printf("\nHybrid KEM (X25519 + Kyber):\n");
    printf("  Hybrid-512:  PK=%zu, SK=%zu, CT=%zu, SS=%zu bytes\n",
           HYBRID_KYBER_512_PUBLIC_KEY_SIZE, HYBRID_KYBER_512_SECRET_KEY_SIZE,
           HYBRID_KYBER_512_CIPHERTEXT_SIZE, HYBRID_KYBER_512_SHARED_SECRET_SIZE);
    printf("  Hybrid-768:  PK=%zu, SK=%zu, CT=%zu, SS=%zu bytes\n",
           HYBRID_KYBER_768_PUBLIC_KEY_SIZE, HYBRID_KYBER_768_SECRET_KEY_SIZE,
           HYBRID_KYBER_768_CIPHERTEXT_SIZE, HYBRID_KYBER_768_SHARED_SECRET_SIZE);
    printf("  Hybrid-1024: PK=%zu, SK=%zu, CT=%zu, SS=%zu bytes\n",
           HYBRID_KYBER_1024_PUBLIC_KEY_SIZE, HYBRID_KYBER_1024_SECRET_KEY_SIZE,
           HYBRID_KYBER_1024_CIPHERTEXT_SIZE, HYBRID_KYBER_1024_SHARED_SECRET_SIZE);
}

/* ============================================================================
 * MAIN FUNCTION
 * ========================================================================== */

int main(int argc, char *argv[]) {
    printf("=== Quantum-Resistant Encryption Toolkit Benchmark ===\n");
    printf("Performance analysis for IoT-optimized post-quantum cryptography\n\n");
    
    // Parse command line arguments
    size_t iterations = 1000;
    bool run_kyber = true;
    bool run_dilithium = true;
    bool run_hybrid = true;
    bool show_sizes = true;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--iterations") == 0 && i + 1 < argc) {
            iterations = atoi(argv[i + 1]);
            i++;
        } else if (strcmp(argv[i], "--no-kyber") == 0) {
            run_kyber = false;
        } else if (strcmp(argv[i], "--no-dilithium") == 0) {
            run_dilithium = false;
        } else if (strcmp(argv[i], "--no-hybrid") == 0) {
            run_hybrid = false;
        } else if (strcmp(argv[i], "--no-sizes") == 0) {
            show_sizes = false;
        } else if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [options]\n", argv[0]);
            printf("Options:\n");
            printf("  --iterations N    Number of iterations per benchmark (default: 1000)\n");
            printf("  --no-kyber        Skip Kyber benchmarks\n");
            printf("  --no-dilithium    Skip Dilithium benchmarks\n");
            printf("  --no-hybrid       Skip hybrid benchmarks\n");
            printf("  --no-sizes        Skip size information\n");
            printf("  --help            Show this help message\n");
            return 0;
        }
    }
    
    printf("Configuration:\n");
    printf("  Iterations: %zu\n", iterations);
    printf("  Kyber: %s\n", run_kyber ? "enabled" : "disabled");
    printf("  Dilithium: %s\n", run_dilithium ? "enabled" : "disabled");
    printf("  Hybrid: %s\n", run_hybrid ? "enabled" : "disabled");
    printf("  Sizes: %s\n", show_sizes ? "enabled" : "disabled");
    
    // Initialize PQC library
    pqc_result_t result = pqc_init();
    if (result != PQC_SUCCESS) {
        printf("Failed to initialize PQC library: %s\n", pqc_error_string(result));
        return 1;
    }
    
    // Show size information
    if (show_sizes) {
        print_size_info();
    }
    
    // Run benchmarks
    benchmark_result_t results[100];
    size_t result_count = 0;
    
    if (run_kyber) {
        printf("\n=== Kyber KEM Benchmarks ===\n");
        
        // Kyber key generation
        for (int level = PQC_KYBER_512; level <= PQC_KYBER_1024; level++) {
            results[result_count++] = benchmark_kyber_keygen(level, iterations);
        }
        
        // Kyber encapsulation
        for (int level = PQC_KYBER_512; level <= PQC_KYBER_1024; level++) {
            results[result_count++] = benchmark_kyber_enc(level, iterations);
        }
        
        // Kyber decapsulation
        for (int level = PQC_KYBER_512; level <= PQC_KYBER_1024; level++) {
            results[result_count++] = benchmark_kyber_dec(level, iterations);
        }
    }
    
    if (run_dilithium) {
        printf("\n=== Dilithium Signature Benchmarks ===\n");
        
        // Dilithium key generation
        for (int level = PQC_DILITHIUM_2; level <= PQC_DILITHIUM_5; level++) {
            results[result_count++] = benchmark_dilithium_keygen(level, iterations);
        }
        
        // Dilithium signing
        for (int level = PQC_DILITHIUM_2; level <= PQC_DILITHIUM_5; level++) {
            results[result_count++] = benchmark_dilithium_sign(level, iterations);
        }
        
        // Dilithium verification
        for (int level = PQC_DILITHIUM_2; level <= PQC_DILITHIUM_5; level++) {
            results[result_count++] = benchmark_dilithium_verify(level, iterations);
        }
    }
    
    if (run_hybrid) {
        printf("\n=== Hybrid KEM Benchmarks ===\n");
        
        // Hybrid KEM operations
        for (int level = PQC_KYBER_512; level <= PQC_KYBER_1024; level++) {
            results[result_count++] = benchmark_hybrid_kem(level, iterations);
        }
    }
    
    // Print results
    print_benchmark_results(results, result_count);
    
    // Cleanup
    pqc_cleanup();
    
    printf("\n=== Benchmark Completed ===\n");
    printf("✓ All benchmarks completed successfully\n");
    printf("✓ Performance data collected for %zu operations\n", result_count);
    
    return 0;
}
