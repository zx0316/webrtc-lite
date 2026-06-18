#!/bin/bash
# macOS 构建脚本
# 使用原生 CMake 和 clang 构建 webrtc-lite

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 配置参数
BUILD_TYPE="${1:-Release}"
ARCH="${2:-universal}"  # universal, arm64, x86_64

echo "=========================================="
echo "  Building webrtc-lite for macOS"
echo "=========================================="
echo "Build Type:   $BUILD_TYPE"
echo "Arch:         $ARCH"
echo ""

build_macos() {
    local arch=$1

    echo "Building for macOS ($arch)..."

    BUILD_DIR="$PROJECT_ROOT/build/macos-${arch}"
    mkdir -p "$BUILD_DIR"
    cd "$BUILD_DIR"

    cmake "$PROJECT_ROOT" \
        -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
        -DCMAKE_OSX_ARCHITECTURES="$arch" \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15 \
        -DBUILD_TESTS=ON \
        -G Ninja

    cmake --build . --config "$BUILD_TYPE" -j$(sysctl -n hw.ncpu)
}

case "$ARCH" in
    universal)
        build_macos "arm64"
        build_macos "x86_64"

        # 合并成通用二进制文件
        OUTPUT_DIR="$PROJECT_ROOT/output/macos/universal"
        mkdir -p "$OUTPUT_DIR/lib"
        mkdir -p "$OUTPUT_DIR/bin"

        # 合并静态库
        if [ -f "$PROJECT_ROOT/build/macos-arm64/libwebrtc-lite.a" ] && \
           [ -f "$PROJECT_ROOT/build/macos-x86_64/libwebrtc-lite.a" ]; then
            lipo -create \
                -output "$OUTPUT_DIR/lib/libwebrtc-lite.a" \
                "$PROJECT_ROOT/build/macos-arm64/libwebrtc-lite.a" \
                "$PROJECT_ROOT/build/macos-x86_64/libwebrtc-lite.a"
        fi

        # 复制测试可执行文件（仅复制一个架构的即可用于开发调试）
        cp -f "$PROJECT_ROOT/build/macos-arm64/bin/webrtc_test" "$OUTPUT_DIR/bin/" 2>/dev/null || true
        ;;
    arm64|x86_64)
        build_macos "$ARCH"
        ;;
    *)
        echo "Error: Unsupported architecture: $ARCH"
        echo "Supported: universal, arm64, x86_64"
        exit 1
        ;;
esac

# 复制头文件
OUTPUT_DIR="$PROJECT_ROOT/output/macos/$ARCH"
mkdir -p "$OUTPUT_DIR"
cp -rf "$PROJECT_ROOT/include" "$OUTPUT_DIR/" 2>/dev/null || true

echo ""
echo "=========================================="
echo "  Build completed successfully!"
echo "  Output: $OUTPUT_DIR"
echo "=========================================="
