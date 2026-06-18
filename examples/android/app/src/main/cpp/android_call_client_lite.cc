/*
 *  WebRTC Lite Android Native Client - 实现文件
 *  参考官方 androidnativeapi 示例实现
 */

#include "android_call_client_lite.h"
#include <android/log.h>
#include <map>
#include <string>

#define LOG_TAG "WebrtcLite-Client"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)

namespace webrtc_lite {

// ---------------------------------------------------------------------------
// 构造函数和析构函数
// ---------------------------------------------------------------------------

AndroidCallClient::AndroidCallClient() : next_handle_(1), closed_(false) {
    LOGI("AndroidCallClient created");
}

AndroidCallClient::~AndroidCallClient() {
    Close();
}

// ---------------------------------------------------------------------------
// PeerConnection 管理
// ---------------------------------------------------------------------------

jlong AndroidCallClient::CreatePeerConnection() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (closed_) {
        LOGE("CreatePeerConnection: Client is closed");
        return 0;
    }

    try {
        // 配置 ICE Server
        webrtc_pc::Configuration config;
        webrtc_pc::IceServer stun_server;
        stun_server.urls.push_back("stun:stun.l.google.com:19302");
        config.ice_servers.push_back(stun_server);

        // 创建 PeerConnection
        auto pc = std::make_shared<webrtc_pc::PeerConnection>(config);
        jlong handle = next_handle_++;

        // 存储连接数据
        ConnectionData data;
        data.peer_connection = pc;
        data.active = true;
        data.handle = handle;

        connections_[handle] = data;

        // 设置事件回调
        SetupEventCallbacks(handle, pc);

        LOGI("PeerConnection created (handle=%lld)", handle);
        return handle;

    } catch (const std::exception& e) {
        LOGE("CreatePeerConnection failed: %s", e.what());
        return 0;
    }
}

void AndroidCallClient::DestroyPeerConnection(jlong handle) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = connections_.find(handle);
    if (it != connections_.end()) {
        if (it->second.peer_connection) {
            it->second.peer_connection->close();
        }
        it->second.active = false;
        connections_.erase(it);
        LOGI("PeerConnection destroyed (handle=%lld)", handle);
    } else {
        LOGW("DestroyPeerConnection: Handle not found (%lld)", handle);
    }
}

void AndroidCallClient::Close() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (closed_) return;

    // 关闭所有连接
    for (auto& pair : connections_) {
        if (pair.second.peer_connection) {
            pair.second.peer_connection->close();
        }
        pair.second.active = false;
    }

    connections_.clear();
    closed_ = true;

    LOGI("AndroidCallClient closed");
}

// ---------------------------------------------------------------------------
// SDP 协商操作
// ---------------------------------------------------------------------------

void AndroidCallClient::CreateOffer(
        jlong handle,
        JNIEnv* env,
        jobject success_callback,
        jobject error_callback) {

    std::shared_ptr<webrtc_pc::PeerConnection> pc;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it == connections_.end() || !it->second.active) {
            InvokeErrorCallback(env, error_callback, "Invalid or inactive PeerConnection handle");
            return;
        }
        pc = it->second.peer_connection;
    }

    // 保存全局引用（防止被 GC 回收）
    jobject success_ref = env->NewGlobalRef(success_callback);
    jobject error_ref = env->NewGlobalRef(error_callback);

    // 设置 Offer 选项
    webrtc_pc::OfferAnswerOptions options;
    options.offer_to_receive_audio = true;
    options.offer_to_receive_video = true;
    options.voice_activity_detection = true;

    // 异步创建 Offer
    pc->create_offer(options,
        [this, success_ref, handle](const webrtc_pc::SessionDescriptionInit& desc) {
            // TODO: 获取当前线程的 JNIEnv（需要 JavaVM 支持）
            JNIEnv* env = nullptr;  // 暂时为空，实际使用时需要 AttachCurrentThread

            if (env && success_ref) {
                InvokeSuccessCallback(env, success_ref,
                    SdpTypeToString(desc.type), desc.sdp);
                env->DeleteGlobalRef(success_ref);
            }

            LOGI("Offer created (handle=%lld)", handle);
        },
        [this, error_ref, handle](const std::string& error) {
            // TODO: 获取 JNIEnv 并调用回调
            LOGE("Create offer failed (handle=%lld): %s", handle, error.c_str());
            if (error_ref) {
                // TODO: DeleteGlobalRef when callback invoked
            }
        });
}

void AndroidCallClient::CreateAnswer(
        jlong handle,
        const std::string& remote_sdp,
        JNIEnv* env,
        jobject success_callback,
        jobject error_callback) {

    std::shared_ptr<webrtc_pc::PeerConnection> pc;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it == connections_.end() || !it->second.active) {
            InvokeErrorCallback(env, error_callback, "Invalid or inactive PeerConnection handle");
            return;
        }
        pc = it->second.peer_connection;
    }

    jobject success_ref = env->NewGlobalRef(success_callback);
    jobject error_ref = env->NewGlobalRef(error_callback);

    // 先设置远端描述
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
                    // TODO: 回调到 Java 层
                    LOGI("Answer created (handle=%lld)", handle);
                },
                [this, error_ref, handle](const std::string& error) {
                    LOGE("Create answer failed (handle=%lld): %s", handle, error.c_str());
                });
        },
        [this, error_ref, handle](const std::string& error) {
            LOGE("Set remote description failed (handle=%lld): %s", handle, error.c_str());
        });
}

// ---------------------------------------------------------------------------
// 远端描述和 ICE 候选
// ---------------------------------------------------------------------------

void AndroidCallClient::SetRemoteDescription(
        jlong handle,
        const std::string& sdp,
        const std::string& type) {

    std::shared_ptr<webrtc_pc::PeerConnection> pc;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it == connections_.end() || !it->second.active) {
            LOGE("SetRemoteDescription: Invalid handle (%lld)", handle);
            return;
        }
        pc = it->second.peer_connection;
    }

    webrtc_pc::SessionDescriptionInit desc;
    desc.sdp = sdp;

    // 转换类型字符串为枚举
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
        [](const std::string& error) {
            LOGE("Set remote description failed: %s", error.c_str());
        });

    LOGI("SetRemoteDescription called (handle=%lld)", handle);
}

void AndroidCallClient::AddIceCandidate(
        jlong handle,
        const std::string& candidate,
        const std::string& sdp_mid,
        int sdp_mline_index) {

    std::shared_ptr<webrtc_pc::PeerConnection> pc;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it == connections_.end() || !it->second.active) {
            LOGE("AddIceCandidate: Invalid handle (%lld)", handle);
            return;
        }
        pc = it->second.peer_connection;
    }

    webrtc_pc::IceCandidateInit ice_candidate;
    ice_candidate.candidate = candidate;
    ice_candidate.sdp_mid = sdp_mid;
    ice_candidate.sdp_mline_index = sdp_mline_index;

    pc->add_ice_candidate(ice_candidate,
        []() { LOGI("ICE candidate added successfully"); },
        [](const std::string& error) {
            LOGE("Add ICE candidate failed: %s", error.c_str());
        });

    LOGI("AddIceCandidate called (handle=%lld)", handle);
}

// ---------------------------------------------------------------------------
// 连接管理
// ---------------------------------------------------------------------------

void AndroidCallClient::Hangup(jlong handle) {
    std::shared_ptr<webrtc_pc::PeerConnection> pc;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = connections_.find(handle);
        if (it == connections_.end() || !it->second.active) {
            LOGW("Hangup: Invalid or inactive handle (%lld)", handle);
            return;
        }
        pc = it->second.peer_connection;
    }

    pc->close();
    LOGI("Connection hung up (handle=%lld)", handle);
}

int AndroidCallClient::GetConnectionState(jlong handle) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = connections_.find(handle);
    if (it == connections_.end() || !it->second.active || !it->second.peer_connection) {
        return -1;
    }

    return static_cast<int>(it->second.peer_connection->connection_state());
}

int AndroidCallClient::GetSignalingState(jlong handle) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = connections_.find(handle);
    if (it == connections_.end() || !it->second.active || !it->second.peer_connection) {
        return -1;
    }

    return static_cast<int>(it->second.peer_connection->signaling_state());
}

// ---------------------------------------------------------------------------
// 私有辅助方法
// ---------------------------------------------------------------------------

void AndroidCallClient::SetupEventCallbacks(
        jlong handle,
        std::shared_ptr<webrtc_pc::PeerConnection>& pc) {

    // ICE 候选事件
    pc->on_ice_candidate = [handle](const webrtc_pc::IceCandidateInit& candidate) {
        LOGI("ICE Candidate (handle=%lld): %s",
             handle, candidate.candidate.c_str());
        // TODO: 通过 JNI 回调通知 Java 层
    };

    // 连接状态变化事件
    pc->on_connection_state_change = [handle]() {
        LOGI("Connection state changed (handle=%lld)", handle);
        // TODO: 通过 JNI 回调通知 Java 层
    };

    // 信令状态变化事件
    pc->on_signaling_state_change = [handle](webrtc_pc::SignalingState state) {
        LOGI("Signaling state changed (handle=%lld): %d",
             handle, static_cast<int>(state));
        // TODO: 通过 JNI 回调通知 Java 层
    };
}

std::string AndroidCallClient::SdpTypeToString(webrtc_pc::SdpType type) {
    switch (type) {
        case webrtc_pc::SdpType::Offer:
            return "offer";
        case webrtc_pc::SdpType::Answer:
            return "answer";
        case webrtc_pc::SdpType::Pranswer:
            return "pranswer";
        case webrtc_pc::SdpType::Rollback:
            return "rollback";
        default:
            return "unknown";
    }
}

void AndroidCallClient::InvokeErrorCallback(
        JNIEnv* env,
        jobject callback,
        const std::string& error) {

    if (!env || !callback) return;

    jclass callback_class = env->GetObjectClass(callback);
    jmethodID on_error_method = env->GetMethodID(callback_class, "onError",
                                                  "(Ljava/lang/String;)V");

    jstring error_jstr = env->NewStringUTF(error.c_str());
    env->CallVoidMethod(callback, on_error_method, error_jstr);

    env->DeleteLocalRef(error_jstr);
    env->DeleteLocalRef(callback_class);
}

void AndroidCallClient::InvokeSuccessCallback(
        JNIEnv* env,
        jobject callback,
        const std::string& type,
        const std::string& sdp) {

    if (!env || !callback) return;

    jclass callback_class = env->GetObjectClass(callback);
    jmethodID method = env->GetMethodID(callback_class, "onSdpReady",
                                         "(Ljava/lang/String;Ljava/lang/String;)V");

    jstring type_jstr = env->NewStringUTF(type.c_str());
    jstring sdp_jstr = env->NewStringUTF(sdp.c_str());

    env->CallVoidMethod(callback, method, type_jstr, sdp_jstr);

    env->DeleteLocalRef(type_jstr);
    env->DeleteLocalRef(sdp_jstr);
    env->DeleteLocalRef(callback_class);
}

}  // namespace webrtc_lite
