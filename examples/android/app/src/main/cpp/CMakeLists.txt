cmake_minimum_required(VERSION 3.22.1)

# 项目名称
project(webrtc-lite-android)

# C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 包含 webrtc-lite 核心库
# 从 examples/android/app/src/main/cpp 回到 webrtc-lite 根目录（6级）
set(WEBRTC_LITE_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../)

# 包含目录
include_directories(
    ${WEBRTC_LITE_ROOT}/include
    ${WEBRTC_LITE_ROOT}/src
    ${WEBRTC_LITE_ROOT}/platform
)

# 源文件（核心库）
set(WEBRTC_SOURCES
    ${WEBRTC_LITE_ROOT}/src/peer_connection.cpp
    ${WEBRTC_LITE_ROOT}/platform/platform_utils.cpp
)

# 源文件（本地 JNI）
set(LOCAL_SOURCES
    native_lib.cpp
    android_call_client_lite.cc
)

# 创建 webrtc-lite 静态库（核心库）
add_library(webrtc-lite-core STATIC ${WEBRTC_SOURCES})

target_include_directories(webrtc-lite-core PUBLIC
    ${WEBRTC_LITE_ROOT}/include
    ${WEBRTC_LITE_ROOT}/src
    ${WEBRTC_LITE_ROOT}/platform
)

# 链接核心库依赖
target_link_libraries(webrtc-lite-core PUBLIC
    log
    android
)

# 创建共享库（JNI 接口）
add_library(${PROJECT_NAME} SHARED ${LOCAL_SOURCES})

# 链接依赖
target_link_libraries(${PROJECT_NAME} PRIVATE
    webrtc-lite-core
    log
    android
)

# 导出所有符号（用于 JNI）
set_target_properties(${PROJECT_NAME} PROPERTIES
    C_VISIBILITY_PRESET default
    CXX_VISIBILITY_PRESET default
)

message(STATUS "==========================================")
message(STATUS " Building webrtc-lite for Android")
message(STATUS " ABI:          ${ANDROID_ABI}")
message(STATUS " API Level:    ${ANDROID_PLATFORM}")
message(STATUS " NDK Version:  ${CMAKE_SYSTEM_VERSION}")
message(STATUS " Root:         ${WEBRTC_LITE_ROOT}")
message(STATUS "==========================================")
