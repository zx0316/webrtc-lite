# webrtc-lite

**轻量级跨平台 WebRTC 库 - 多端一码实现**

支持平台：Android / iOS / 鸿蒙 (HarmonyOS) / Windows / macOS / Linux

---

## 📁 项目结构（标准多端一码架构）

```
webrtc-lite/
│
├── 📚 核心代码（所有平台共用）
│   ├── CMakeLists.txt              # 主构建系统
│   ├── include/                    # 公共头文件
│   │   └── webrtc.h
│   ├── src/                        # 核心实现
│   │   ├── peer_connection.h       # PeerConnection API 定义
│   │   └── peer_connection.cpp     # 核心逻辑实现
│   └── platform/                   # 平台抽象层
│       ├── platform_utils.h        # 平台工具接口
│       └── platform_utils.cpp      # 平台特定实现
│
├── 🔨 构建脚本
│   └── build_scripts/
│       ├── build_android.sh        # Android NDK 构建
│       ├── build_ios.sh            # iOS Xcode 构建
│       ├── build_harmonyos.sh      # 鸿蒙 NDK 构建
│       ├── build_windows.bat       # Windows MSVC 构建
│       ├── build_macos.sh          # macOS Clang 构建
│       └── build_all.sh            # 一键构建所有平台
│
├── 📱 各平台示例应用（独立子项目）
│   ├── examples/
│   │   ├── android/                # ✅ Android 完整示例
│   │   │   ├── build.gradle        # 项目级 Gradle 配置
│   │   │   ├── settings.gradle     # 项目设置
│   │   │   ├── gradle.properties   # Gradle 属性
│   │   │   ├── gradlew             # Gradle Wrapper (Unix)
│   │   │   ├── gradlew.bat         # Gradle Wrapper (Windows)
│   │   │   └── src/main/
│   │   │       ├── cpp/            # JNI + 原生代码
│   │   │       └── java/           # Java/Kotlin 代码
│   │   │
│   │   ├── ios/                    # iOS 示例（预留）
│   │   ├── harmonyos/              # 鸿蒙示例（预留）
│   │   ├── windows/                # Windows 示例（预留）
│   │   └── desktop/                # 桌面端示例 (macOS/Linux)
│   │
│   └── test/                       # 单元测试
│
└── 📖 文档
    └── README.md                   # 本文件
```

---

## 🚀 快速开始

### 选择你的目标平台：

#### 🤖 **Android** （推荐，功能完整）

```bash
# 方式一：Android Studio 打开（推荐）
1. 打开 Android Studio
2. File → Open → 选择 `examples/android/` 目录
3. 等待 Gradle 同步完成
4. 连接设备或启动模拟器
5. 点击 Run 按钮 ▶️

# 方式二：命令行构建
cd examples/android
chmod +x gradlew
./gradlew assembleDebug
./gradlew installDebug
```

#### 🍎 **macOS / Linux**

```bash
# 使用 CMake 构建
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# 运行测试
./bin/webrtc_test
```

#### 🪟 **Windows**

```batch
# 使用 CMake 构建
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

---

## 📦 构建所有平台

```bash
# 从项目根目录执行
./build_scripts/build_all.sh all

# 或只构建特定平台
./build_scripts/build_all.sh android    # 仅 Android
./build_scripts/build_all.sh macos      # 仅 macOS
./build_scripts/build_all.sh ios        # 仅 iOS
```

---

## 🏗️ 架构设计

### 分层架构

```
┌─────────────────────────────────────────────────────┐
│                  应用层 (Examples)                    │
│   Android App | iOS App | HarmonyOS | Desktop CLI   │
├─────────────────────────────────────────────────────┤
│                  平台适配层 (Platform)                 │
│   Android JNI | iOS Obj-C | HarmonyOS NDK | Win32   │
├─────────────────────────────────────────────────────┤
│                  核心库层 (Core)                      │
│   PeerConnection | SDP | ICE | DataChannel          │
├─────────────────────────────────────────────────────┤
│                  抽象接口层 (API)                     │
│   webrtc.h | peer_connection.h | platform_utils.h   │
└─────────────────────────────────────────────────────┘
```

### 多端一码实现方式

1. **核心代码 100% 复用**: `src/` 和 `include/` 目录在所有平台间共享
2. **平台差异隔离**: `platform/` 目录通过宏定义 (`#ifdef`) 处理平台特定逻辑
3. **独立示例项目**: 每个平台的示例都是独立的子项目，有自己的构建系统
4. **统一构建入口**: `build_scripts/` 提供一键构建所有平台的脚本

---

## 📱 Android 示例详细说明

### 功能特性
- ✅ PeerConnection 完整生命周期管理
- ✅ SDP 协商 (Offer/Answer 异步操作)
- ✅ ICE 候选交换
- ✅ 连接状态实时监控
- ✅ Java ↔ Native 无缝桥接 (JNI)
- ✅ 多线程安全架构 (HandlerThread)

### 项目结构
```
examples/android/
├── app/                          # 应用模块
│   ├── src/main/
│   │   ├── java/.../MainActivity.java    # 主界面
│   │   ├── java/.../CallClient.java      # 调用客户端封装
│   │   ├── cpp/native_lib.cpp           # JNI 实现
│   │   ├── cpp/android_call_client_lite.* # 原生客户端
│   │   └── res/layout/activity_main.xml # UI 布局
│   └── build.gradle               # 模块配置
├── build.gradle                   # 项目级配置
├── settings.gradle                # 项目设置
├── gradle.properties              # Gradle 属性
├── gradlew / gradlew.bat          # Gradle Wrapper
└── README.md                      # 详细文档
```

### API 使用示例

参见 [examples/android/README.md](examples/android/README.md)

---

## 🔧 开发指南

### 添加新平台支持

1. 在 `platform/platform_utils.cpp` 中添加新的 `#ifdef PLATFORM_XXX`
2. 创建 `examples/xxx/` 目录和示例项目
3. 在 `build_scripts/` 中添加构建脚本
4. 更新本 README 文档

### 扩展功能

当前已实现的接口：
- [x] PeerConnection 生命周期
- [x] SDP Offer/Answer 协商
- [x] ICE 候选交换
- [x] DataChannel 基础框架
- [ ] 视频捕获与渲染（可扩展）
- [ ] 音频处理（可扩展）
- [ ] 信令服务器集成（可扩展）

---

## 📋 系统要求

| 平台 | 最低版本 | 工具链 |
|------|----------|--------|
| Android | API 24 (7.0) | NDK 26+, CMake 3.22+ |
| iOS | iOS 12.0+ | Xcode 14+, CMake 3.16+ |
| 鸿蒙 | API 9+ | DevEco Studio 3.0+ |
| Windows | Windows 10+ | Visual Studio 2022, MSVC v143 |
| macOS | 10.15+ | Xcode 14+ 或 Clang 14+ |
| Linux | Ubuntu 20.04+ | GCC 11+ 或 Clang 14+ |

---

## 🛠️ 故障排除

### Android 构建问题

**问题**: `Unable to find method 'DependencyHandler.module()'`

**解决**:
1. 删除 `.gradle/` 和 `build/` 目录
2. 确保 AGP 版本 >= 8.2.0 且 Gradle >= 8.4
3. 在 Android Studio 中: File → Invalidate Caches / Restart

详见 [examples/android/README.md](examples/android/README.md)

### 其他平台问题

参见各平台示例目录下的 README 文件。

---

## 📄 许可证

基于 BSD 许可证，参考 WebRTC 开源项目。

---

## 🤝 贡献指南

欢迎提交 Issue 和 Pull Request！

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/amazing-feature`)
3. 提交更改 (`git commit -m 'Add amazing feature'`)
4. 推送到分支 (`git push origin feature/amazing-feature`)
5. 打开 Pull Request

---

## 📞 联系方式

- Issues: [GitHub Issues](https://github.com/your-repo/webrtc-lite/issues)
- Discussions: [GitHub Discussions](https://github.com/your-repo/webrtc-lite/discussions)

---

**最后更新**: 2026-06-18  
**版本**: 1.0.0  
**状态**: ✅ 可用 (Android 已完整实现，其他平台预留扩展接口)
