#!/bin/bash

# install_liboqs.sh - Install liboqs for secure quantum-resistant cryptography

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if running on supported platform
check_platform() {
    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        PLATFORM="linux"
    elif [[ "$OSTYPE" == "darwin"* ]]; then
        PLATFORM="macos"
    else
        print_error "Unsupported platform: $OSTYPE"
        print_error "This script supports Linux and macOS only."
        exit 1
    fi
    print_status "Detected platform: $PLATFORM"
}

# Install dependencies
install_dependencies() {
    print_status "Installing dependencies..."
    
    if [[ "$PLATFORM" == "linux" ]]; then
        if command -v apt-get &> /dev/null; then
            sudo apt-get update
            sudo apt-get install -y build-essential cmake git pkg-config libssl-dev
        elif command -v yum &> /dev/null; then
            sudo yum groupinstall -y "Development Tools"
            sudo yum install -y cmake git pkg-config openssl-devel
        elif command -v dnf &> /dev/null; then
            sudo dnf groupinstall -y "Development Tools"
            sudo dnf install -y cmake git pkg-config openssl-devel
        else
            print_error "Unsupported Linux distribution. Please install build tools manually."
            exit 1
        fi
    elif [[ "$PLATFORM" == "macos" ]]; then
        if ! command -v brew &> /dev/null; then
            print_error "Homebrew not found. Please install Homebrew first."
            exit 1
        fi
        brew install cmake pkg-config openssl
    fi
    
    print_success "Dependencies installed"
}

# Download and build liboqs
build_liboqs() {
    print_status "Building liboqs from source..."
    
    # Create build directory
    mkdir -p deps/liboqs/build
    cd deps/liboqs
    
    # Clone liboqs if not already present
    if [ ! -d "liboqs" ]; then
        print_status "Cloning liboqs repository..."
        git clone https://github.com/open-quantum-safe/liboqs.git
    fi
    
    cd liboqs
    
    # Create build directory
    mkdir -p build
    cd build
    
    # Configure with optimizations for IoT devices
    print_status "Configuring liboqs build..."
    cmake -DCMAKE_BUILD_TYPE=Release \
          -DOQS_USE_OPENSSL=ON \
          -DOQS_DIST_BUILD=ON \
          -DOQS_ENABLE_KEM_kyber_512=ON \
          -DOQS_ENABLE_KEM_kyber_768=ON \
          -DOQS_ENABLE_KEM_kyber_1024=ON \
          -DOQS_ENABLE_SIG_dilithium_2=ON \
          -DOQS_ENABLE_SIG_dilithium_3=ON \
          -DOQS_ENABLE_SIG_dilithium_5=ON \
          -DOQS_ENABLE_KEM_x25519=ON \
          -DOQS_ENABLE_SIG_ed25519=ON \
          ..
    
    # Build
    print_status "Building liboqs (this may take several minutes)..."
    make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
    
    # Install
    print_status "Installing liboqs..."
    sudo make install
    
    # Update library cache
    if command -v ldconfig &> /dev/null; then
        sudo ldconfig
    fi
    
    cd ../../..
    print_success "liboqs built and installed successfully"
}

# Test liboqs installation
test_liboqs() {
    print_status "Testing liboqs installation..."
    
    # Compile and run test
    cd deps/liboqs
    gcc -o test_liboqs test_liboqs.c -loqs
    ./test_liboqs
    
    if [ $? -eq 0 ]; then
        print_success "liboqs test passed"
    else
        print_error "liboqs test failed"
        exit 1
    fi
    
    cd ../..
}

# Main installation process
main() {
    echo "=== liboqs Installation Script ==="
    echo "This script will install liboqs for secure quantum-resistant cryptography"
    echo ""
    
    check_platform
    install_dependencies
    build_liboqs
    test_liboqs
    
    echo ""
    print_success "liboqs installation completed successfully!"
    echo ""
    echo "You can now build the secure quantum-resistant encryption toolkit:"
    echo "  mkdir build && cd build"
    echo "  cmake .."
    echo "  make"
    echo ""
    echo "To test the secure implementation:"
    echo "  ./tests/test_secure_crypto"
}

# Run main function
main "$@"
