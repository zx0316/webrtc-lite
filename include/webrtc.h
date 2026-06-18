#ifndef WEBRTC_H
#define WEBRTC_H

/**
 * WebRTC Lite - 轻量级跨平台 WebRTC 库
 *
 * 多端一码实现，支持 Android / iOS / 鸿蒙 / Windows / macOS / Linux
 * 参考官方 WebRTC androidnativeapi 示例实现
 */

#include "peer_connection.h"

// 版本信息
#ifndef WEBRTC_LITE_VERSION
#define WEBRTC_LITE_VERSION "1.0.0"
#endif

// 平台检测
#if defined(__ANDROID__)
    #define PLATFORM_ANDROID 1
    #define PLATFORM_NAME "Android"
#elif defined(__APPLE__)
    #include <TargetConditionals.h>
    #if TARGET_OS_IPHONE || TARGET_OS_SIMULATOR
        #define PLATFORM_IOS 1
        #define PLATFORM_NAME "iOS"
    #else
        #define PLATFORM_MACOS 1
        #define PLATFORM_NAME "macOS"
    #endif
#elif defined(_WIN32) || defined(_WIN64)
    #define PLATFORM_WINDOWS 1
    #define PLATFORM_NAME "Windows"
#elif defined(__linux__)
    #define PLATFORM_LINUX 1
    #define PLATFORM_NAME "Linux"
#else
    #define PLATFORM_UNKNOWN 1
    #define PLATFORM_NAME "Unknown"
#endif

namespace webrtc_lite {

/**
 * 初始化 WebRTC 库
 */
inline bool Initialize() {
    return true;  // 平台特定初始化由 PlatformUtils 处理
}

/**
 * 关闭 WebRTC 库
 */
inline void Shutdown() {
    // 平台特定清理由 PlatformUtils 处理
}

/**
 * 获取版本号
 */
inline const char* GetVersion() {
    return WEBRTC_LITE_VERSION;
}

/**
 * 获取平台名称
 */
inline const char* GetPlatformName() {
    return PLATFORM_NAME;
}

}  // namespace webrtc_lite

#endif  // WEBRTC_H
