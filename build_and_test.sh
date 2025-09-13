#!/bin/bash

# Build and Test Script for Quantum-Resistant Encryption Toolkit
# Supports Raspberry Pi 4 and ESP32-CAM testing

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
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

# Function to detect platform
detect_platform() {
    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        if [[ $(uname -m) == "aarch64" ]] || [[ $(uname -m) == "armv7l" ]]; then
            PLATFORM="rpi4"
        elif [[ $(uname -m) == "x86_64" ]]; then
            PLATFORM="linux"
        else
            PLATFORM="unknown"
        fi
    elif [[ "$OSTYPE" == "darwin"* ]]; then
        PLATFORM="macos"
    else
        PLATFORM="unknown"
    fi
}

# Function to install dependencies
install_dependencies() {
    print_status "Installing dependencies for $PLATFORM..."
    
    case $PLATFORM in
        "rpi4")
            sudo apt update
            sudo apt install -y build-essential cmake pkg-config git
            sudo apt install -y libc6-dev libssl-dev wiringpi
            sudo apt install -y raspistill net-tools
            ;;
        "linux")
            sudo apt update
            sudo apt install -y build-essential cmake pkg-config git
            sudo apt install -y libc6-dev libssl-dev
            ;;
        "macos")
            if ! command -v brew &> /dev/null; then
                print_error "Homebrew not found. Please install Homebrew first."
                exit 1
            fi
            brew install cmake pkg-config
            ;;
        *)
            print_warning "Unknown platform. Please install dependencies manually."
            ;;
    esac
    
    print_success "Dependencies installed successfully"
}

# Function to build the project
build_project() {
    print_status "Building project..."
    
    # Create build directory
    mkdir -p build
    cd build
    
    # Configure with CMake
    cmake -DCMAKE_BUILD_TYPE=Release \
          -DBUILD_TESTS=ON \
          -DBUILD_EXAMPLES=ON \
          -DBUILD_BENCHMARKS=ON \
          ..
    
    # Build
    make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
    
    cd ..
    print_success "Build completed successfully"
}

# Function to run tests
run_tests() {
    print_status "Running tests..."
    
    cd build
    
    # Run unit tests
    if [ -f "tests/test_kem" ]; then
        print_status "Running KEM tests..."
        ./tests/test_kem
        print_success "KEM tests passed"
    fi
    
    if [ -f "tests/test_sig" ]; then
        print_status "Running signature tests..."
        ./tests/test_sig
        print_success "Signature tests passed"
    fi
    
    # Run benchmarks
    if [ -f "benchmarks/bench" ]; then
        print_status "Running performance benchmarks..."
        ./benchmarks/bench --iterations 100
        print_success "Performance benchmarks completed"
    fi
    
    # Run power benchmarks
    if [ -f "benchmarks/power_bench" ]; then
        print_status "Running power benchmarks..."
        ./benchmarks/power_bench $PLATFORM
        print_success "Power benchmarks completed"
    fi
    
    cd ..
}

# Function to run platform-specific tests
run_platform_tests() {
    print_status "Running platform-specific tests..."
    
    cd build
    
    case $PLATFORM in
        "rpi4")
            if [ -f "examples/rpi4_test" ]; then
                print_status "Running RPi4 specific tests..."
                ./examples/rpi4_test
                print_success "RPi4 tests completed"
            fi
            ;;
        "linux")
            if [ -f "examples/rpi4_test" ]; then
                print_status "Running Linux tests..."
                ./examples/rpi4_test
                print_success "Linux tests completed"
            fi
            ;;
        *)
            print_warning "No platform-specific tests available for $PLATFORM"
            ;;
    esac
    
    cd ..
}

# Function to run cross-platform demo
run_cross_platform_demo() {
    print_status "Running cross-platform communication demo..."
    
    cd build
    
    if [ -f "examples/cross_platform_demo" ]; then
        print_status "Starting server mode..."
        ./examples/cross_platform_demo server &
        SERVER_PID=$!
        
        sleep 2
        
        print_status "Starting client mode..."
        ./examples/cross_platform_demo client 127.0.0.1
        
        # Cleanup
        kill $SERVER_PID 2>/dev/null || true
        print_success "Cross-platform demo completed"
    else
        print_warning "Cross-platform demo not available"
    fi
    
    cd ..
}

# Function to show usage
show_usage() {
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  -h, --help              Show this help message"
    echo "  -d, --dependencies      Install dependencies only"
    echo "  -b, --build             Build project only"
    echo "  -t, --test              Run tests only"
    echo "  -p, --platform-test     Run platform-specific tests only"
    echo "  -c, --cross-platform    Run cross-platform demo only"
    echo "  -a, --all               Run all tests (default)"
    echo "  --no-deps               Skip dependency installation"
    echo ""
    echo "Examples:"
    echo "  $0                      # Run all tests"
    echo "  $0 --build              # Build only"
    echo "  $0 --test               # Run tests only"
    echo "  $0 --no-deps --build    # Build without installing dependencies"
}

# Main function
main() {
    # Parse command line arguments
    INSTALL_DEPS=true
    BUILD=true
    TEST=true
    PLATFORM_TEST=true
    CROSS_PLATFORM=true
    
    while [[ $# -gt 0 ]]; do
        case $1 in
            -h|--help)
                show_usage
                exit 0
                ;;
            -d|--dependencies)
                INSTALL_DEPS=true
                BUILD=false
                TEST=false
                PLATFORM_TEST=false
                CROSS_PLATFORM=false
                shift
                ;;
            -b|--build)
                INSTALL_DEPS=false
                BUILD=true
                TEST=false
                PLATFORM_TEST=false
                CROSS_PLATFORM=false
                shift
                ;;
            -t|--test)
                INSTALL_DEPS=false
                BUILD=false
                TEST=true
                PLATFORM_TEST=false
                CROSS_PLATFORM=false
                shift
                ;;
            -p|--platform-test)
                INSTALL_DEPS=false
                BUILD=false
                TEST=false
                PLATFORM_TEST=true
                CROSS_PLATFORM=false
                shift
                ;;
            -c|--cross-platform)
                INSTALL_DEPS=false
                BUILD=false
                TEST=false
                PLATFORM_TEST=false
                CROSS_PLATFORM=true
                shift
                ;;
            -a|--all)
                INSTALL_DEPS=true
                BUILD=true
                TEST=true
                PLATFORM_TEST=true
                CROSS_PLATFORM=true
                shift
                ;;
            --no-deps)
                INSTALL_DEPS=false
                shift
                ;;
            *)
                print_error "Unknown option: $1"
                show_usage
                exit 1
                ;;
        esac
    done
    
    # Detect platform
    detect_platform
    print_status "Detected platform: $PLATFORM"
    
    # Install dependencies
    if [ "$INSTALL_DEPS" = true ]; then
        install_dependencies
    fi
    
    # Build project
    if [ "$BUILD" = true ]; then
        build_project
    fi
    
    # Run tests
    if [ "$TEST" = true ]; then
        run_tests
    fi
    
    # Run platform-specific tests
    if [ "$PLATFORM_TEST" = true ]; then
        run_platform_tests
    fi
    
    # Run cross-platform demo
    if [ "$CROSS_PLATFORM" = true ]; then
        run_cross_platform_demo
    fi
    
    print_success "All operations completed successfully!"
    print_status "You can now test the toolkit on your hardware:"
    print_status "  - Raspberry Pi 4: ./build/examples/rpi4_test"
    print_status "  - ESP32-CAM: Use ESP-IDF to build and flash esp32_cam_test.c"
    print_status "  - Cross-platform: ./build/examples/cross_platform_demo"
}

# Run main function
main "$@"
