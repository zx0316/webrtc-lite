// 鸿蒙 (HarmonyOS) 示例 - 使用 webrtc-lite 库
#include <hilog/log.h>
#include <napi/native_api.h>

#include "webrtc.h"
#include "peer_connection.h"

#undef LOG_TAG
#define LOG_TAG "WebrtcLiteExample"

namespace WebrtcLiteExample {

static webrtc_pc::PeerConnection* g_peerConnection = nullptr;

static napi_value CreatePeerConnection(napi_env env, napi_callback_info info) {
    napi_status status;

    try {
        g_peerConnection = new webrtc_pc::PeerConnection();
        OH_LOG_INFO(LOG_APP, "PeerConnection created on HarmonyOS");

        napi_value result;
        status = napi_get_boolean(env, true, &result);
        return result;
    } catch (const std::exception& e) {
        OH_LOG_ERROR(LOG_APP, "Failed to create PeerConnection: %{public}s", e.what());

        napi_value result;
        status = napi_get_boolean(env, false, &result);
        return result;
    }
}

static napi_value DestroyPeerConnection(napi_env env, napi_callback_info info) {
    napi_status status;

    if (g_peerConnection) {
        delete g_peerConnection;
        g_peerConnection = nullptr;
        OH_LOG_INFO(LOG_APP, "PeerConnection destroyed");
    }

    napi_value result;
    status = napi_get_boolean(env, true, &result);
    return result;
}

static napi_value CreateOffer(napi_env env, napi_callback_info info) {
    napi_status status;

    if (!g_peerConnection) {
        OH_LOG_ERROR(LOG_APP, "PeerConnection not initialized");
        napi_value result;
        status = napi_get_boolean(env, false, &result);
        return result;
    }

    webrtc_pc::OfferAnswerOptions options;
    options.offer_to_receive_audio = true;
    options.offer_to_receive_video = true;

    g_peerConnection->create_offer(options,
        [](const webrtc_pc::SessionDescriptionInit& desc) {
            OH_LOG_INFO(LOG_APP, "Offer created:\n%{public}s", desc.sdp.c_str());
        },
        [](const std::string& error) {
            OH_LOG_ERROR(LOG_APP, "Create offer failed: %{public}s", error.c_str());
        });

    OH_LOG_INFO(LOG_APP, "createOffer called");

    napi_value result;
    status = napi_get_boolean(env, true, &result);
    return result;
}

static napi_value Init(napi_env env, napi exports) {
    napi_property_descriptor desc[] = {
        {"createPeerConnection", nullptr, CreatePeerConnection, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"destroyPeerConnection", nullptr, DestroyPeerConnection, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"createOffer", nullptr, CreateOffer, nullptr, nullptr, nullptr, napi_default, nullptr},
    };

    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);

    OH_LOG_INFO(LOG_APP, "webrtc-lite HarmonyOS module initialized");

    return exports;
}

}  // namespace WebrtcLiteExample

extern "C" __attribute__((visibility("default"))) napi_value
RegisterModule(napi_env env, napi_callback_info info) {
    napi_value exports;
    napi_status status = napi_get_null(env, &exports);
    return WebrtcLiteExample::Init(env, exports);
}
