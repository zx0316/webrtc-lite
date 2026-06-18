#!/bin/bash
# 统一构建脚本 - 一键构建所有平台
#
# 用法:
#   ./build_all.sh [platform]
#
# 平台:
#   all        - 构建所有平台（默认）
#   android    - 仅构建 Android
#   ios        - 仅构建 iOS
#   harmonyos  - 仅构建鸿蒙
#   windows    - 仅构建 Windows（需要在 Windows 环境下运行）
#   macos      - 仅构建 macOS
#   linux      - 仅构建 Linux

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

PLATFORM="${1:-all}"

echo "╔══════════════════════════════════════════╗"
echo "║     webrtc-lite Multi-Platform Build     ║"
echo "╚══════════════════════════════════════════╝"
echo ""
echo "Platform: $PLATFORM"
echo "Date: $(date)"
echo ""

build_platform() {
    local platform=$1
    local script=$2

    echo "────────────────────────────────────────"
    echo " Building for $platform"
    echo "────────────────────────────────────────"
    echo ""

    if [ -f "$script" ]; then
        bash "$script" ${BUILD_TYPE:-Release}
        echo ""
        echo "✓ $platform build completed successfully!"
    else
        echo "✗ Build script not found: $script"
        return 1
    fi
}

case "$PLATFORM" in
    all)
        build_platform "macOS" "$SCRIPT_DIR/build_macos.sh"
        build_platform "Android" "$SCRIPT_DIR/build_android.sh"
        build_platform "iOS" "$SCRIPT_DIR/build_ios.sh"
        build_platform "HarmonyOS" "$SCRIPT_DIR/build_harmonyos.sh"

        echo ""
        echo "╔══════════════════════════════════════════╗"
        echo "║          All Builds Completed!          ║"
        echo "╚══════════════════════════════════════════╝"
        echo ""
        echo "Output directories:"
        ls -la "$PROJECT_ROOT/output/" 2>/dev/null || echo "No output generated"
        ;;

    android)
        build_platform "Android" "$SCRIPT_DIR/build_android.sh"
        ;;

    ios)
        build_platform "iOS" "$SCRIPT_DIR/build_ios.sh"
        ;;

    harmonyos)
        build_platform "HarmonyOS" "$SCRIPT_DIR/build_harmonyos.sh"
        ;;

    windows)
        if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "cygwin" ]]; then
            cmd //c "$SCRIPT_DIR\\build_windows.bat"
        else
            echo "Error: Windows builds must be run on Windows"
            exit 1
        fi
        ;;

    macos|linux)
        build_platform "${PLATFORM^}" "$SCRIPT_DIR/build_${PLATFORM}.sh"
        ;;

    *)
        echo "Usage: $0 [platform]"
        echo ""
        echo "Platforms:"
        echo "  all        - Build all platforms (default)"
        echo "  android    - Build Android only"
        echo "  ios        - Build iOS only"
        echo "  harmonyos  - Build HarmonyOS only"
        echo "  windows    - Build Windows only (Windows environment required)"
        echo "  macos      - Build macOS only"
        echo "  linux      - Build Linux only"
        exit 1
        ;;
esac

echo ""
echo "Build process completed at $(date)"
