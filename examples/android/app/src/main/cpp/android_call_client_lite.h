/*
 *  WebRTC Lite Android Native Client
 *  参考官方 androidnativeapi 示例实现
 *
 *  功能：
 *  - PeerConnection 生命周期管理
 *  - SDP 协商 (Offer/Answer)
 *  - ICE 候选交换
 *  - 连接状态监控
 */

#ifndef WEBRTC_LITE_ANDROID_CALL_CLIENT_H_
#define WEBRTC_LITE_ANDROID_CALL_CLIENT_H_

#include <jni.h>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "peer_connection.h"

namespace webrtc_lite {

/**
 * AndroidCallClient - Android 平台的原生调用客户端
 *
 * 该类封装了 PeerConnection 的完整生命周期管理，提供与 Java 层的 JNI 接口。
 *
 * 设计特点：
 * - 线程安全：使用 mutex 保护共享状态
 * - 资源管理：RAII 模式自动释放资源
 * - 回调支持：支持异步回调机制
 *
 * 使用示例：
 * @code
 *   auto client = std::make_unique<AndroidCallClient>();
 *   jlong handle = client->CreatePeerConnection();
 *   client->CreateOffer(handle, success_cb, error_cb);
 *   client->Hangup(handle);
 *   client->DestroyPeerConnection(handle);
 * @endcode
 */
class AndroidCallClient {
public:
    /**
     * 构造函数
     */
    AndroidCallClient();

    /**
     * 析构函数 - 自动清理所有资源
     */
    ~AndroidCallClient();

    // 禁止拷贝和赋值
    AndroidCallClient(const AndroidCallClient&) = delete;
    AndroidCallClient& operator=(const AndroidCallClient&) = delete;

    /**
     * 创建新的 PeerConnection
     *
     * @return 连接句柄 (>0 表示成功, 0 表示失败)
     */
    jlong CreatePeerConnection();

    /**
     * 创建 Offer (异步)
     *
     * @param handle PeerConnection 句柄
     * @param env JNIEnv 指针
     * @param success_callback Java 成功回调对象
     * @param error_callback Java 错误回调对象
     */
    void CreateOffer(
            jlong handle,
            JNIEnv* env,
            jobject success_callback,
            jobject error_callback);

    /**
     * 创建 Answer (异步)
     *
     * @param handle PeerConnection 句柄
     * @param remote_sdp 远端 SDP
     * @param env JNIEnv 指针
     * @param success_callback Java 成功回调对象
     * @param error_callback Java 错误回调对象
     */
    void CreateAnswer(
            jlong handle,
            const std::string& remote_sdp,
            JNIEnv* env,
            jobject success_callback,
            jobject error_callback);

    /**
     * 设置远端描述
     *
     * @param handle PeerConnection 句柄
     * @param sdp SDP 内容
     * @param type 类型 ("offer" / "answer")
     */
    void SetRemoteDescription(jlong handle, const std::string& sdp, const std::string& type);

    /**
     * 添加 ICE 候选
     *
     * @param handle PeerConnection 句柄
     * @param candidate ICE 候选字符串
     * @param sdp_mid SDP mid
     * @param sdp_mline_index M-line index
     */
    void AddIceCandidate(
            jlong handle,
            const std::string& candidate,
            const std::string& sdp_mid,
            int sdp_mline_index);

    /**
     * 挂断连接
     *
     * @param handle PeerConnection 句柄
     */
    void Hangup(jlong handle);

    /**
     * 销毁 PeerConnection
     *
     * @param handle PeerConnection 句柄
     */
    void DestroyPeerConnection(jlong handle);

    /**
     * 获取连接状态
     *
     * @param handle PeerConnection 句柄
     * @return 连接状态码 (-1=错误, 0-5 对应 PeerConnectionState 枚举)
     */
    int GetConnectionState(jlong handle);

    /**
     * 获取信令状态
     *
     * @param handle PeerConnection 句柄
     * @return 信令状态码 (-1=错误, 0-5 对应 SignalingState 枚举)
     */
    int GetSignalingState(jlong handle);

    /**
     * 关闭客户端并释放所有资源
     */
    void Close();

private:
    /**
     * 内部 PeerConnection 数据结构
     */
    struct ConnectionData {
        std::shared_ptr<webrtc_pc::PeerConnection> peer_connection;
        bool active;
        jlong handle;

        ConnectionData() : active(false), handle(0) {}
    };

    /**
     * 设置事件回调
     */
    void SetupEventCallbacks(jlong handle, std::shared_ptr<webrtc_pc::PeerConnection>& pc);

    /**
     * 转换 SdpType 为字符串
     */
    static std::string SdpTypeToString(webrtc_pc::SdpType type);

    /**
     * 调用 Java 错误回调
     */
    static void InvokeErrorCallback(
            JNIEnv* env,
            jobject callback,
            const std::string& error);

    /**
     * 调用 Java 成功回调
     */
    static void InvokeSuccessCallback(
            JNIEnv* env,
            jobject callback,
            const std::string& type,
            const std::string& sdp);

    // 连接映射表
    std::map<jlong, ConnectionData> connections_;

    // 线程安全互斥锁
    mutable std::mutex mutex_;

    // 下一个可用的句柄 ID
    jlong next_handle_ = 1;

    // 是否已关闭
    bool closed_ = false;
};

}  // namespace webrtc_lite

#endif  // WEBRTC_LITE_ANDROID_CALL_CLIENT_H_
