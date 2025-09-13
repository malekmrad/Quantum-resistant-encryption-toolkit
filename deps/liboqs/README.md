# liboqs Integration

This directory contains the integration with liboqs (Open Quantum Safe), the reference implementation for post-quantum cryptography.

## Installation

### Option 1: Use Pre-built liboqs (Recommended)
```bash
# Download pre-built liboqs
wget https://github.com/open-quantum-safe/liboqs/releases/download/0.8.0/liboqs-0.8.0-linux-x64.tar.gz
tar -xzf liboqs-0.8.0-linux-x64.tar.gz
```

### Option 2: Build from Source
```bash
# Clone liboqs
git clone https://github.com/open-quantum-safe/liboqs.git
cd liboqs

# Build with optimizations for IoT devices
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release \
      -DOQS_USE_OPENSSL=ON \
      -DOQS_DIST_BUILD=ON \
      -DOQS_ENABLE_KEM_kyber_512=ON \
      -DOQS_ENABLE_KEM_kyber_768=ON \
      -DOQS_ENABLE_KEM_kyber_1024=ON \
      -DOQS_ENABLE_SIG_dilithium_2=ON \
      -DOQS_ENABLE_SIG_dilithium_3=ON \
      -DOQS_ENABLE_SIG_dilithium_5=ON \
      ..

make -j$(nproc)
sudo make install
```

## Supported Algorithms

- **Kyber-512/768/1024** (NIST Level 1/3/5)
- **Dilithium-2/3/5** (NIST Level 2/3/5)
- **X25519** (for hybrid mode)
- **ChaCha20** (for RNG)

## Security Features

- ✅ **NIST-approved algorithms**
- ✅ **Side-channel resistant implementations**
- ✅ **Constant-time operations**
- ✅ **Hardware RNG support**
- ✅ **Memory-safe operations**
- ✅ **Extensively tested and audited**
