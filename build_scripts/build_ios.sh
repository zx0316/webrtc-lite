#!/bin/bash
# iOS 构建脚本
# 使用 Xcode 和 CMake 构建 webrtc-lite

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 配置参数
BUILD_TYPE="${1:-Release}"
PLATFORM="${2:-all}"  # ios, ios_simulator, or all

echo "=========================================="
echo "  Building webrtc-lite for iOS"
echo "=========================================="
echo "Build Type:   $BUILD_TYPE"
echo "Platform:     $PLATFORM"
echo ""

build_ios() {
    local platform=$1
    local os=$2
    local arch=$3

    echo "Building for $platform ($arch)..."

    BUILD_DIR="$PROJECT_ROOT/build/ios-${platform,,}"
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"

    cmake "$PROJECT_ROOT" \
        -DCMAKE_SYSTEM_NAME=iOS \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
        -DCMAKE_OSX_ARCHITECTURES="$arch" \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        -DBUILD_TESTS=OFF \
        -DIOS_PLATFORM="$platform" \
        -G Xcode

    cmake --build . --config "$BUILD_TYPE" -j$(sysctl -n hw.ncpu)
}

# 构建不同架构
if [ "$PLATFORM" = "all" ] || [ "$PLATFORM" = "ios" ]; then
    build_ios "OS" "iphoneos" "arm64"
fi

if [ "$PLATFORM" = "all" ] || [ "$PLATFORM" = "ios_simulator" ]; then
    build_ios "SIMULATOR" "iphonesimulator" "x86_64;arm64"
fi

echo ""
echo "=========================================="
echo "  Build completed successfully!"
echo "=========================================="

# 创建 XCFramework（如果构建了所有架构）
if [ "$PLATFORM" = "all" ]; then
    OUTPUT_DIR="$PROJECT_ROOT/output/ios"
    mkdir -p "$OUTPUT_DIR"

    # 创建通用库（使用 lipo 合并多个架构）
    if [ -d "$PROJECT_ROOT/build/ios-os" ]; then
        mkdir -p "$OUTPUT_DIR/lib"
        cd "$PROJECT_ROOT/build/ios-os"
        lipo -create -output "$OUTPUT_DIR/lib/libwebrtc-lite.a" \
            $(find . -name "*.a" -path "*/Release-iphoneos/*")
    fi

    cp -rf "$PROJECT_ROOT/include" "$OUTPUT_DIR/" 2>/dev/null || true

    echo "Output copied to: $OUTPUT_DIR"
fi
