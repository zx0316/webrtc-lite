#!/bin/bash
# 鸿蒙 (HarmonyOS) 构建脚本
# 使用 HarmonyOS NDK 和 CMake 构建 webrtc-lite

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# 配置参数
HARMONYOS_SDK_HOME="${HARMONYOS_SDK_HOME:-$HOME/Library/Huawei/Sdk/hmscore}"
BUILD_TYPE="${1:-Release}"
TARGET_CPU="${2:-arm64-v8a}"  # arm64-v8a, armeabi-v7a, x86_64

echo "=========================================="
echo "  Building webrtc-lite for HarmonyOS"
echo "=========================================="
echo "SDK:          $HARMONYOS_SDK_HOME"
echo "Build Type:   $BUILD_TYPE"
echo "Target CPU:   $TARGET_CPU"
echo ""

# 检查 SDK 是否存在
if [ ! -d "$HARMONYOS_SDK_HOME" ]; then
    echo "Error: HarmonyOS SDK not found at $HARMONYOS_SDK_HOME"
    echo "Please set HARMONYOS_SDK_HOME environment variable"
    exit 1
fi

# 设置 NDK 路径
HARMONYOS_NDK="$HARMONYOS_SDK_HOME/native"
TOOLCHAIN_FILE="$HARMONYOS_NDK/build/cmake/ohos.toolchain.cmake"

if [ ! -f "$TOOLCHAIN_FILE" ]; then
    echo "Error: HarmonyOS toolchain file not found at $TOOLCHAIN_FILE"
    exit 1
fi

# 创建构建目录
BUILD_DIR="$PROJECT_ROOT/build/harmonyos-$TARGET_CPU"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# CMake 配置
cmake "$PROJECT_ROOT" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN_FILE" \
    -DOHOS_ARCH="$TARGET_CPU" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DHARMONYOS=ON \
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
OUTPUT_DIR="$PROJECT_ROOT/output/harmonyos/$TARGET_CPU"
mkdir -p "$OUTPUT_DIR/lib"
cp -f "$BUILD_DIR/lib/"*.a "$OUTPUT_DIR/lib/" 2>/dev/null || true
cp -rf "$PROJECT_ROOT/include" "$OUTPUT_DIR/" 2>/dev/null || true

echo "Output copied to: $OUTPUT_DIR"
