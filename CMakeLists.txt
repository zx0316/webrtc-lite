cmake_minimum_required(VERSION 3.16)
project(webrtc-lite VERSION 1.0.0 LANGUAGES CXX)

# C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 输出目录
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 包含目录
include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src
)

# 平台检测宏定义
if(ANDROID)
    add_compile_definitions(PLATFORM_ANDROID)
    message(STATUS "Building for Android (API level: ${ANDROID_API})")
elseif(IOS)
    add_compile_definitions(PLATFORM_IOS)
    message(STATUS "Building for iOS")
elseif(HARMONYOS)
    add_compile_definitions(PLATFORM_HARMONYOS)
    message(STATUS "Building for HarmonyOS")
elseif(WIN32)
    add_compile_definitions(PLATFORM_WINDOWS)
    message(STATUS "Building for Windows")
elseif(APPLE)
    add_compile_definitions(PLATFORM_MACOS)
    message(STATUS "Building for macOS")
else()
    add_compile_definitions(PLATFORM_LINUX)
    message(STATUS "Building for Linux")
endif()

# 核心库源文件（共用）
set(WEBRTC_LITE_SOURCES
    src/peer_connection.cpp
    platform/platform_utils.cpp
)

# 核心库头文件
set(WEBRTC_LITE_HEADERS
    include/webrtc.h
    src/peer_connection.h
)

# 创建核心静态库
add_library(${PROJECT_NAME} STATIC ${WEBRTC_LITE_SOURCES} ${WEBRTC_LITE_HEADERS})
target_include_directories(${PROJECT_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# 链接线程库（多平台支持）
find_package(Threads REQUIRED)
target_link_libraries(${PROJECT_NAME} PUBLIC Threads::Threads)

# 平台特定的链接库
if(ANDROID)
    target_link_libraries(${PROJECT_NAME}
        PUBLIC
            log
            android
    )
elseif(IOS)
    # iOS 特定框架
    find_library(FOUNDATION_FRAMEWORK Foundation)
    find_library(UIKIT_FRAMEWORK UIKit)
    target_link_libraries(${PROJECT_NAME}
        PUBLIC
            ${FOUNDATION_FRAMEWORK}
            ${UIKIT_FRAMEWORK}
    )
    set_target_properties(${PROJECT_NAME} PROPERTIES
        FRAMEWORK TRUE
        XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "12.0"
    )
elseif(HARMONYOS)
    # 鸿蒙特定配置
    target_link_libraries(${PROJECT_NAME}
        PUBLIC
            libhilog_ndk.z.so
            libace_ndk.z.so
    )
elseif(WIN32)
    target_link_libraries(${PROJECT_NAME}
        PUBLIC
            ws2_32
            winmm
    )
elseif(APPLE)
    # macOS 特定框架
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
    find_library(SYSTEMCONFIGURATION_FRAMEWORK SystemConfiguration)
    target_link_libraries(${PROJECT_NAME}
        PUBLIC
            ${COREFOUNDATION_FRAMEWORK}
            ${SYSTEMCONFIGURATION_FRAMEWORK}
    )
endif()

# 导出符号（可选，用于生成动态库时的版本控制）
if(BUILD_SHARED_LIBS OR BUILD_SHARED)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION 1
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
endif()

# 测试模块
option(BUILD_TESTS "Build test executable" ON)
if(BUILD_TESTS)
    enable_testing()
    add_executable(webrtc_test
        test/test_runner.cpp
        test/test_example.cpp
    )
    target_link_libraries(webrtc_test PRIVATE ${PROJECT_NAME})

    # 添加测试
    add_test(NAME webrtc_tests COMMAND webrtc_test)
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME}
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
    INCLUDES DESTINATION include
)

install(FILES ${WEBRTC_LITE_HEADERS} DESTINATION include/webrtc-lite)

# 打印构建信息
message(STATUS "")
message(STATUS "========== webrtc-lite Build Configuration ==========")
message(STATUS "Version:       ${PROJECT_VERSION}")
message(STATUS "Build Type:    ${CMAKE_BUILD_TYPE}")
message(STATUS "Platform:      ${CMAKE_SYSTEM_NAME}")
message(Status "Compiler:      ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "=====================================================")
message(STATUS "")
