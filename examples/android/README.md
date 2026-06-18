# WebRTC Lite Android 示例

> ⚠️ **重要提示**：这是一个**独立的 Android 子项目**，请使用 Android Studio **直接打开本目录** (`examples/android/`)，而不是项目根目录！

基于官方 [androidnativeapi](https://webrtc.googlesource.com/src/+/main/examples/androidnativeapi/) 示例实现的轻量级 WebRTC Android 应用。

## 功能特性

- **PeerConnection 生命周期管理**: 创建、销毁、挂断
- **SDP 协商**: Offer/Answer 异步协商
- **ICE 候选交换**: 支持添加 ICE 候选
- **连接状态监控**: 实时监控信令状态和连接状态
- **多线程架构**: 使用 HandlerThread 处理异步操作
- **JNI 桥接**: Java ↔ Native 无缝交互

## 项目结构

```
examples/android/                          # ← Android Studio 打开此目录！
├── build.gradle                          # 项目级 Gradle 配置
├── settings.gradle                       # 项目设置（包含 app 模块）
├── gradle.properties                     # Gradle 属性配置
├── gradlew / gradlew.bat                 # Gradle Wrapper 脚本
└── src/main/
    ├── AndroidManifest.xml               # 应用清单
│   ├── cpp/
│   │   ├── CMakeLists.txt                # NDK CMake 配置
│   │   ├── native_lib.cpp                # JNI 实现（主入口）
│   │   ├── android_call_client_lite.h    # 原生客户端头文件
│   │   └── android_call_client_lite.cc   # 原生客户端实现
│   ├── java/com/example/webrtclite/
│   │   ├── MainActivity.java             # 主界面 Activity
│   │   └── CallClient.java               # 调用客户端封装类
│   └── res/
│       ├── layout/activity_main.xml      # UI 布局
│       └── values/strings.xml            # 字符串资源
```

## 架构设计

### 分层架构

```
┌─────────────────────────────────────┐
│         MainActivity (UI 层)        │  ← 用户交互
├─────────────────────────────────────┤
│         CallClient (业务层)          │  ← 逻辑封装 + 线程管理
├─────────────────────────────────────┤
│     native_lib.cpp (JNI 桥接层)     │  ← Java ↔ Native 转换
├─────────────────────────────────────┤
│  AndroidCallClient (原生实现层)      │  ← PeerConnection 管理
├─────────────────────────────────────┤
│     webrtc-lite (核心库)            │  ← 平台无关的 WebRTC 实现
└─────────────────────────────────────┘
```

### 核心组件

#### 1. **MainActivity** (主界面)
- UI 初始化和事件处理
- 生命周期管理
- 状态显示和更新

#### 2. **CallClient** (调用客户端)
- 封装 JNI 原生方法调用
- 提供 Java 友好的异步接口
- 使用 `HandlerThread` 处理后台任务
- 回调接口定义

#### 3. **NativeCallClient** / **AndroidCallClient** (原生客户端)
- PeerConnection 生命周期管理
- 线程安全的状态管理
- SDP 协商逻辑实现
- ICE 候选处理

#### 4. **native_lib.cpp** (JNI 桥接)
- JNI 函数导出
- Java 对象引用管理
- 类型转换（Java ↔ C++）
- 全局回调对象管理

## 使用方法

### 1. 环境要求

- **Android Studio**: Hedgehog 或更高版本
- **NDK**: 26.x 或更高版本
- **minSdkVersion**: 24 (Android 7.0)
- **targetSdkVersion**: 34
- **CMake**: 3.22.1+

### 2. 构建步骤

```bash
# 克隆项目
git clone <repository-url>
cd webrtc-lite

# 方式一：使用 Android Studio 打开
1. File → Open → 选择 webrtc-lite 目录
2. 同步 Gradle（自动下载依赖）
3. 连接设备或启动模拟器
4. Run → Run 'app'

# 方式二：命令行构建
./gradlew assembleDebug

# 安装到设备
./gradlew installDebug
```

### 3. API 使用示例

#### 创建连接并协商

```java
// 1. 创建 CallClient
CallClient client = new CallClient(context);

// 2. 创建 PeerConnection
long handle = client.createPeerConnection();
if (handle > 0) {
    Log.i(TAG, "PeerConnection created: " + handle);
}

// 3. 创建 Offer（异步）
client.createOffer(handle,
    new CallClient.SdpCallback() {
        @Override
        public void onSdpCreated(SessionDescription sdp) {
            // 成功回调 - 将 sdp 发送给远端
            Log.i(TAG, "Offer created:\n" + sdp.sdp);
        }

        @Override
        public void onError(String error) {
            // 错误回调
            Log.e(TAG, "Error: " + error);
        }
    }
);

// 4. 设置远端 Answer
client.setRemoteDescription(handle, remoteSdp, "answer");

// 5. 添加 ICE 候选
client.addIceCandidate(handle, candidateStr, sdpMid, mLineIndex);

// 6. 监听状态变化
int state = client.getConnectionState(handle);
Log.i(TAG, "Connection state: " + state);

// 7. 挂断连接
client.hangup(handle);

// 8. 销毁 PeerConnection
client.destroyPeerConnection(handle);

// 9. 关闭客户端（在 onDestroy 中调用）
client.close();
```

#### 完整的 Activity 示例

参见 `MainActivity.java` 的完整实现。

## 与官方示例对比

| 特性 | 官方 androidnativeapi | webrtc-lite 示例 |
|------|------------------------|------------------|
| **视频通话** | 支持（SurfaceViewRenderer） | 预留接口（可扩展） |
| **音频** | 支持 | 预留接口（可扩展） |
| **DataChannel** | 不支持 | ✅ 支持 |
| **SDP 协商** | ✅ | ✅ |
| **ICE 交换** | ✅ | ✅ |
| **多平台支持** | 仅 Android | ✅ 多端一码 |
| **代码量** | 较大（完整 WebRTC） | 轻量级（~1000 行） |
| **构建复杂度** | 需要 GN/Ninja | 标准 CMake/Gradle |

## 扩展指南

### 添加视频通话功能

如果需要完整的音视频通话功能，可以：

1. **集成 WebRTC 库**:
   ```gradle
   implementation 'org.webrtc:google-webrtc:1.0.+'
   ```

2. **扩展 AndroidCallClient**:
   - 添加视频捕获器 (`VideoCapturer`)
   - 添加视频渲染器 (`SurfaceViewRenderer`)
   - 实现 `VideoTrack` 和 `AudioTrack`

3. **参考官方示例代码**:
   - 查看 `/Users/matrix/Work/Webrtc/src/examples/androidnativeapi/jni/android_call_client.cc`
   - 学习视频管道的搭建方式

### 添加 DataChannel 功能

当前已支持 DataChannel 基础接口：

```java
// TODO: 在 CallClient 中添加以下方法
public void createDataChannel(long handle, String label);
public void sendData(long handle, String data);
public void closeDataChannel(long handle);
```

## 调试技巧

### 查看 Logcat 日志

```bash
# 过滤 webrtc-lite 日志
adb logcat | grep -E "(WebrtcLite|webrtc)"

# 查看特定标签
adb logcat -s WebrtcLite-MainActivity
adb logcat -s WebrtcLite-CallClient
adb logcat -s WebrtcLite-JNI
adb logcat -s WebrtcLite-Client
```

### 常见问题

**Q: 编译失败提示找不到 jni.h?**
A: 这是正常的，需要在 Android 构建环境中编译。macOS 本地开发时可以忽略这些错误。

**Q: 运行时崩溃？**
A: 检查：
1. NDK 版本是否匹配
2. 是否正确加载了 native library
3. ABI 是否兼容设备架构

**Q: 无法创建 PeerConnection？**
A: 检查日志输出，确认：
1. 权限已授予（INTERNET）
2. STUN 服务器可达
3. 内存充足

## 许可证

本项目基于 BSD 许可证，参考 WebRTC 项目。
