#!/bin/bash
# Android 构建脚本
# 使用 Android NDK 和 CMake 构建 webrtc-lite

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 配置参数
ANDROID_NDK_HOME="${ANDROID_NDK_HOME:-$HOME/Library/Android/sdk/ndk/26.1.10909125}"
ANDROID_API_LEVEL=24
BUILD_TYPE="${1:-Release}"
ABI="${2:-arm64-v8a}"

echo "=========================================="
echo "  Building webrtc-lite for Android"
echo "=========================================="
echo "NDK:          $ANDROID_NDK_HOME"
echo "API Level:    $ANDROID_API_LEVEL"
echo "Build Type:   $BUILD_TYPE"
echo "ABI:          $ABI"
echo ""

# 检查 NDK 是否存在
if [ ! -d "$ANDROID_NDK_HOME" ]; then
    echo "Error: Android NDK not found at $ANDROID_NDK_HOME"
    echo "Please set ANDROID_NDK_HOME environment variable"
    exit 1
fi

# 创建构建目录
BUILD_DIR="$PROJECT_ROOT/build/android-$ABI"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# CMake 配置
cmake "$PROJECT_ROOT" \
    -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$ABI" \
    -DANDROID_PLATFORM="android-$ANDROID_API_LEVEL" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DBUILD_TESTS=OFF \
    -G Ninja

# 构建
cmake --build . --config "$BUILD_TYPE" -j$(sysctl -n hw.ncpu)

echo ""
echo "=========================================="
echo "  Build completed successfully!"
echo "  Output: $BUILD_DIR/lib/"
echo "=========================================="

# 复制输出到统一目录
OUTPUT_DIR="$PROJECT_ROOT/output/android/$ABI"
mkdir -p "$OUTPUT_DIR/lib"
cp -f "$BUILD_DIR/lib/"*.a "$OUTPUT_DIR/lib/" 2>/dev/null || true
cp -rf "$PROJECT_ROOT/include" "$OUTPUT_DIR/" 2>/dev/null || true

echo "Output copied to: $OUTPUT_DIR"
