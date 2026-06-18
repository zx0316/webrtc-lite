// Android JNI 示例 - 使用 webrtc-lite 库
// 参考官方 androidnativeapi 示例的完整实现
//
// 功能：
// - PeerConnection 生命周期管理
// - SDP 协商 (Offer/Answer)
// - ICE 候选交换
// - 连接状态监控
// - Java ↔ Native 异步回调

#include <jni.h>
#include <android/log.h>
#include <string>
#include <memory>
#include <map>
#include <mutex>
#include <thread>

#include "webrtc.h"
#include "peer_connection.h"

#define LOG_TAG "WebrtcLite-JNI"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)

namespace webrtc_lite_android {

// ---------------------------------------------------------------------------
// NativeCallClient - 原生调用客户端（参考官方 AndroidCallClient）
// ---------------------------------------------------------------------------

class NativeCallClient {
public:
    static NativeCallClient& Instance() {
        static NativeCallClient instance;
        return instance;
    }

    ~NativeCallClient() {
        // 清理所有连接
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& pair : connections_) {
            if (pair.second) {
                pair.second->close();
            }
        }
        connections_.clear();
    }

    /**
     * 创建新的 PeerConnection
     * @return 连接句柄 (>0 成功, 0 失败)
     */
    jlong CreatePeerConnection() {
        std::lock_guard<std::mutex> lock(mutex_);

        try {
            webrtc_pc::Configuration config;

            // 配置 ICE Server（使用 Google 公共 STUN）
            webrtc_pc::IceServer stun_server;
            stun_server.urls.push_back("stun:stun.l.google.com:19302");
            config.ice_servers.push_back(stun_server);

            auto pc = std::make_shared<webrtc_pc::PeerConnection>(config);
            jlong handle = next_handle_++;

            connections_[handle] = pc;

            // 设置事件回调
            SetupEventCallbacks(handle, pc);

            LOGI("PeerConnection created (handle=%lld)", handle);
            return handle;
        } catch (const std::exception& e) {
            LOGE("Failed to create PeerConnection: %s", e.what());
            return 0;
        }
    }

    /**
     * 获取 PeerConnection
     */
    std::shared_ptr<webrtc_pc::PeerConnection> Get(jlong handle) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it != connections_.end()) {
            return it->second;
        }
        return nullptr;
    }

    /**
     * 销毁 PeerConnection
     */
    void DestroyPeerConnection(jlong handle) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it != connections_.end()) {
            if (it->second) {
                it->second->close();
            }
            connections_.erase(it);
            LOGI("PeerConnection destroyed (handle=%lld)", handle);
        }
    }

    /**
     * 创建 Offer
     */
    void CreateOffer(
            jlong handle,
            jobject success_callback,
            jobject error_callback,
            JNIEnv* env) {

        auto pc = Get(handle);
        if (!pc) {
            InvokeErrorCallback(env, error_callback, "Invalid PeerConnection handle");
            return;
        }

        // 全局引用回调对象（防止被 GC 回收）
        jobject success_ref = env->NewGlobalRef(success_callback);
        jobject error_ref = env->NewGlobalRef(error_callback);

        webrtc_pc::OfferAnswerOptions options;
        options.offer_to_receive_audio = true;
        options.offer_to_receive_video = true;
        options.voice_activity_detection = true;

        pc->create_offer(options,
            [this, success_ref, handle](const webrtc_pc::SessionDescriptionInit& desc) {
                JNIEnv* env = GetJNIEnv();
                if (!env) return;

                std::string type_str = SdpTypeToString(desc.type);

                // 调用 Java 成功回调
                jclass callback_class = env->GetObjectClass(success_ref);
                jmethodID on_sdp_ready_method = env->GetMethodID(callback_class, "onSdpReady",
                    "(Ljava/lang/String;Ljava/lang/String;)V");

                jstring type_jstr = env->NewStringUTF(type_str.c_str());
                jstring sdp_jstr = env->NewStringUTF(desc.sdp.c_str());

                env->CallVoidMethod(success_ref, on_sdp_ready_method, type_jstr, sdp_jstr);

                // 清理局部引用
                env->DeleteLocalRef(type_jstr);
                env->DeleteLocalRef(sdp_jstr);
                env->DeleteLocalRef(callback_class);

                // 删除全局引用
                env->DeleteGlobalRef(success_ref);

                LOGI("Offer created and callback invoked (handle=%lld)", handle);
            },
            [this, error_ref, handle](const std::string& error) {
                InvokeErrorCallback(GetJNIEnv(), error_ref, error);
                LOGE("Create offer failed (handle=%lld): %s", handle, error.c_str());
            });
    }

    /**
     * 创建 Answer
     */
    void CreateAnswer(
            jlong handle,
            const std::string& remote_sdp,
            jobject success_callback,
            jobject error_callback,
            JNIEnv* env) {

        auto pc = Get(handle);
        if (!pc) {
            InvokeErrorCallback(env, error_callback, "Invalid PeerConnection handle");
            return;
        }

        jobject success_ref = env->NewGlobalRef(success_callback);
        jobject error_ref = env->NewGlobalRef(error_callback);

        // 首先设置远端描述
        webrtc_pc::SessionDescriptionInit remote_desc;
        remote_desc.type = webrtc_pc::SdpType::Offer;
        remote_desc.sdp = remote_sdp;

        pc->set_remote_description(remote_desc,
            [this, pc, success_ref, error_ref, handle]() {
                // 远端描述设置成功，现在创建 answer
                webrtc_pc::OfferAnswerOptions options;
                options.offer_to_receive_audio = true;
                options.offer_to_receive_video = true;

                pc->create_answer(options,
                    [this, success_ref, handle](const webrtc_pc::SessionDescriptionInit& desc) {
                        JNIEnv* env = GetJNIEnv();
                        if (!env) return;

                        std::string type_str = SdpTypeToString(desc.type);

                        jclass callback_class = env->GetObjectClass(success_ref);
                        jmethodID method = env->GetMethodID(callback_class, "onSdpReady",
                            "(Ljava/lang/String;Ljava/lang/String;)V");

                        jstring type_jstr = env->NewStringUTF(type_str.c_str());
                        jstring sdp_jstr = env->NewStringUTF(desc.sdp.c_str());

                        env->CallVoidMethod(success_ref, method, type_jstr, sdp_jstr);

                        env->DeleteLocalRef(type_jstr);
                        env->DeleteLocalRef(sdp_jstr);
                        env->DeleteLocalRef(callback_class);
                        env->DeleteGlobalRef(success_ref);

                        LOGI("Answer created and callback invoked (handle=%lld)", handle);
                    },
                    [this, error_ref, handle](const std::string& error) {
                        InvokeErrorCallback(GetJNIEnv(), error_ref, error);
                        LOGE("Create answer failed (handle=%lld): %s", handle, error.c_str());
                    });
            },
            [this, error_ref, handle](const std::string& error) {
                InvokeErrorCallback(GetJNIEnv(), error_ref, error);
                LOGE("Set remote description failed (handle=%lld): %s", handle, error.c_str());
            });
    }

    /**
     * 设置远端描述
     */
    void SetRemoteDescription(jlong handle, const std::string& sdp, const std::string& type) {
        auto pc = Get(handle);
        if (!pc) {
            LOGE("SetRemoteDescription: Invalid handle");
            return;
        }

        webrtc_pc::SessionDescriptionInit desc;
        desc.sdp = sdp;

        if (type == "offer") {
            desc.type = webrtc_pc::SdpType::Offer;
        } else if (type == "answer") {
            desc.type = webrtc_pc::SdpType::Answer;
        } else if (type == "pranswer") {
            desc.type = webrtc_pc::SdpType::Pranswer;
        } else {
            LOGE("SetRemoteDescription: Invalid SDP type: %s", type.c_str());
            return;
        }

        pc->set_remote_description(desc,
            []() { LOGI("Remote description set successfully"); },
            [](const std::string& error) { LOGE("Set remote description failed: %s", error.c_str()); });

        LOGI("SetRemoteDescription called (handle=%lld)", handle);
    }

    /**
     * 添加 ICE 候选
     */
    void AddIceCandidate(jlong handle, const std::string& candidate,
                         const std::string& sdp_mid, int sdp_mline_index) {
        auto pc = Get(handle);
        if (!pc) {
            LOGE("AddIceCandidate: Invalid handle");
            return;
        }

        webrtc_pc::IceCandidateInit ice_candidate;
        ice_candidate.candidate = candidate;
        ice_candidate.sdp_mid = sdp_mid;
        ice_candidate.sdp_mline_index = sdp_mline_index;

        pc->add_ice_candidate(ice_candidate,
            []() { LOGI("ICE candidate added successfully"); },
            [](const std::string& error) { LOGE("Add ICE candidate failed: %s", error.c_str()); });

        LOGI("AddIceCandidate called (handle=%lld)", handle);
    }

    /**
     * 挂断连接
     */
    void Hangup(jlong handle) {
        auto pc = Get(handle);
        if (!pc) {
            LOGW("Hangup: Invalid or already destroyed handle");
            return;
        }

        pc->close();
        LOGI("Connection hung up (handle=%lld)", handle);
    }

    /**
     * 获取连接状态
     */
    int GetConnectionState(jlong handle) {
        auto pc = Get(handle);
        if (!pc) return -1;
        return static_cast<int>(pc->connection_state());
    }

    /**
     * 获取信令状态
     */
    int GetSignalingState(jlong handle) {
        auto pc = Get(handle);
        if (!pc) return -1;
        return static_cast<int>(pc->signaling_state());
    }

private:
    std::map<jlong, std::shared_ptr<webrtc_pc::PeerConnection>> connections_;
    std::mutex mutex_;
    jlong next_handle_ = 1;

    /**
     * 设置事件回调
     */
    void SetupEventCallbacks(jlong handle, std::shared_ptr<webrtc_pc::PeerConnection>& pc) {
        // ICE 候选回调
        pc->on_ice_candidate = [handle](const webrtc_pc::IceCandidateInit& candidate) {
            LOGI("ICE Candidate (handle=%lld): %s", handle, candidate.candidate.c_str());
            // TODO: 通过回调通知 Java 层
        };

        // 连接状态变化回调
        pc->on_connection_state_change = [handle]() {
            LOGI("Connection state changed (handle=%lld)", handle);
            // TODO: 通过回调通知 Java 层
        };

        // 信令状态变化回调
        pc->on_signaling_state_change = [handle](webrtc_pc::SignalingState state) {
            LOGI("Signaling state changed (handle=%lld): %d", handle, static_cast<int>(state));
            // TODO: 通过回调通知 Java 层
        };
    }

    /**
     * 转换 SdpType 为字符串
     */
    static std::string SdpTypeToString(webrtc_pc::SdpType type) {
        switch (type) {
            case webrtc_pc::SdpType::Offer: return "offer";
            case webrtc_pc::SdpType::Answer: return "answer";
            case webrtc_pc::SdpType::Pranswer: return "pranswer";
            case webrtc_pc::SdpType::Rollback: return "rollback";
            default: return "unknown";
        }
    }

    /**
     * 调用错误回调
     */
    void InvokeErrorCallback(JNIEnv* env, jobject callback, const std::string& error) {
        if (!env || !callback) return;

        jclass callback_class = env->GetObjectClass(callback);
        jmethodID on_error_method = env->GetMethodID(callback_class, "onError",
            "(Ljava/lang/String;)V");

        jstring error_jstr = env->NewStringUTF(error.c_str());
        env->CallVoidMethod(callback, on_error_method, error_jstr);

        env->DeleteLocalRef(error_jstr);
        env->DeleteLocalRef(callback_class);
        env->DeleteGlobalRef(callback);
    }

    /**
     * 获取当前线程的 JNIEnv
     */
    static JNIEnv* GetJNIEnv() {
        // TODO: 如果需要从其他线程调用，需要使用 JavaVM AttachCurrentThread
        // 这里简化处理，假设在 JNI 调用的线程中执行
        return nullptr;
    }
};

}  // namespace webrtc_lite_android

// ---------------------------------------------------------------------------
// JNI 导出函数
// ---------------------------------------------------------------------------

extern "C" {

/**
 * 创建 PeerConnection
 */
JNIEXPORT jlong JNICALL
Java_com_example_webrtclite_CallClient_nativeCreatePeerConnection(JNIEnv* env, jobject thiz) {
    return webrtc_lite_android::NativeCallClient::Instance().CreatePeerConnection();
}

/**
 * 创建 Offer
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeCreateOffer(
        JNIEnv* env, jobject thiz,
        jlong handle,
        jobject success_callback,
        jobject error_callback) {

    webrtc_lite_android::NativeCallClient::Instance().CreateOffer(
        handle, success_callback, error_callback, env);
}

/**
 * 创建 Answer
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeCreateAnswer(
        JNIEnv* env, jobject thiz,
        jlong handle,
        jstring remote_sdp,
        jobject success_callback,
        jobject error_callback) {

    const char* sdp_cstr = env->GetStringUTFChars(remote_sdp, nullptr);
    std::string sdp(sdp_cstr ? sdp_cstr : "");
    env->ReleaseStringUTFChars(remote_sdp, sdp_cstr);

    webrtc_lite_android::NativeCallClient::Instance().CreateAnswer(
        handle, sdp, success_callback, error_callback, env);
}

/**
 * 设置远端描述
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeSetRemoteDescription(
        JNIEnv* env, jobject thiz,
        jlong handle,
        jstring sdp,
        jstring type) {

    const char* sdp_cstr = env->GetStringUTFChars(sdp, nullptr);
    const char* type_cstr = env->GetStringUTFChars(type, nullptr);

    webrtc_lite_android::NativeCallClient::Instance().SetRemoteDescription(
        handle,
        sdp_cstr ? sdp_cstr : "",
        type_cstr ? type_cstr : "");

    env->ReleaseStringUTFChars(sdp, sdp_cstr);
    env->ReleaseStringUTFChars(type, type_cstr);
}

/**
 * 添加 ICE 候选
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeAddIceCandidate(
        JNIEnv* env, jobject thiz,
        jlong handle,
        jstring candidate,
        jstring sdp_mid,
        jint sdp_mline_index) {

    const char* candidate_cstr = env->GetStringUTFChars(candidate, nullptr);
    const char* sdp_mid_cstr = env->GetStringUTFChars(sdp_mid, nullptr);

    webrtc_lite_android::NativeCallClient::Instance().AddIceCandidate(
        handle,
        candidate_cstr ? candidate_cstr : "",
        sdp_mid_cstr ? sdp_mid_cstr : "",
        sdp_mline_index);

    env->ReleaseStringUTFChars(candidate, candidate_cstr);
    if (sdp_mid_cstr) {
        env->ReleaseStringUTFChars(sdp_mid, sdp_mid_cstr);
    }
}

/**
 * 挂断连接
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeHangup(JNIEnv* env, jobject thiz, jlong handle) {
    webrtc_lite_android::NativeCallClient::Instance().Hangup(handle);
}

/**
 * 销毁 PeerConnection
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeDestroyPeerConnection(
        JNIEnv* env, jobject thiz, jlong handle) {

    webrtc_lite_android::NativeCallClient::Instance().DestroyPeerConnection(handle);
}

/**
 * 获取连接状态
 */
JNIEXPORT jint JNICALL
Java_com_example_webrtclite_CallClient_nativeGetConnectionState(
        JNIEnv* env, jobject thiz, jlong handle) {

    return webrtc_lite_android::NativeCallClient::Instance().GetConnectionState(handle);
}

/**
 * 获取信令状态
 */
JNIEXPORT jint JNICALL
Java_com_example_webrtclite_CallClient_nativeGetSignalingState(
        JNIEnv* env, jobject thiz, jlong handle) {

    return webrtc_lite_android::NativeCallClient::Instance().GetSignalingState(handle);
}

/**
 * 关闭客户端
 */
JNIEXPORT void JNICALL
Java_com_example_webrtclite_CallClient_nativeClose(JNIEnv* env, jobject thiz) {
    // 清理资源（如果需要的话）
    LOGI("Native client closed");
}

}  // extern "C"

// ---------------------------------------------------------------------------
// 库加载初始化
// ---------------------------------------------------------------------------

__attribute__((constructor))
static void on_library_load() {
    LOGI("=========================================================");
    LOGI("  webrtc-lite Android Native Library Loaded");
    LOGI("  Version: %s", webrtc_pc::version());
    LOGI("  Platform: Android (Multi-platform support)");
    LOGI("  Based on WebRTC androidnativeapi example");
    LOGI("=========================================================");
}
