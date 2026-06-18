// macOS/Linux 示例 - 使用 webrtc-lite 库
#include <iostream>
#include <thread>
#include <chrono>

#include "webrtc.h"
#include "peer_connection.h"

using namespace webrtc_pc;

class DesktopExample {
public:
    void Run() {
        std::cout << "===========================================" << std::endl;
        std::cout << "  webrtc-lite Desktop Example" << std::endl;
#ifdef PLATFORM_MACOS
        std::cout << "  Platform: macOS" << std::endl;
#elif defined(PLATFORM_LINUX)
        std::cout << "  Platform: Linux" << std::endl;
#else
        std::cout << "  Platform: Unknown" << std::endl;
#endif
        std::cout << "===========================================" << std::endl;

        // 创建 PeerConnection
        Configuration config;
        IceServer server;
        server.urls.push_back("stun:stun.l.google.com:19302");
        config.ice_servers.push_back(server);

        PeerConnection pc(config);
        std::cout << "\n[Desktop] PeerConnection created" << std::endl;
        std::cout << "[Desktop] Version: " << version() << std::endl;

        // 设置事件回调
        pc.on_ice_candidate = [](const IceCandidateInit& candidate) {
            std::cout << "\n[Desktop] ICE Candidate received:" << std::endl;
            std::cout << candidate.candidate << std::endl;
        };

        pc.on_connection_state_change = []() {
            std::cout << "[Desktop] Connection state changed" << std::endl;
        };

        // 创建 Offer
        OfferAnswerOptions options;
        options.offer_to_receive_audio = true;
        options.offer_to_receive_video = true;

        std::cout << "\n[Desktop] Creating offer..." << std::endl;

        pc.create_offer(options,
            [](const SessionDescriptionInit& desc) {
                std::cout << "\n[Desktop] Offer created:" << std::endl;
                std::cout << "Type: " << static_cast<int>(desc.type) << std::endl;
                std::cout << "SDP:\n" << desc.sdp << std::endl;
            },
            [](const std::string& error) {
                std::cerr << "[Desktop] Create offer failed: " << error << std::endl;
            });

        // 等待异步操作完成
        std::this_thread::sleep_for(std::chrono::seconds(2));

        // 显示状态
        std::cout << "\n[Desktop] Current State:" << std::endl;
        std::cout << "  Signaling State: "
                  << static_cast<int>(pc.signaling_state()) << std::endl;
        std::cout << "  ICE Gathering State: "
                  << static_cast<int>(pc.ice_gathering_state()) << std::endl;
        std::cout << "  ICE Connection State: "
                  << static_cast<int>(pc.ice_connection_state()) << std::endl;
        std::cout << "  Connection State: "
                  << static_cast<int>(pc.connection_state()) << std::endl;

        // 关闭连接
        pc.close();
        std::cout << "\n[Desktop] PeerConnection closed" << std::endl;

        std::cout << "\n===========================================" << std::endl;
        std::cout << "  Desktop Example completed!" << std::endl;
        std::cout << "===========================================" << std::endl;
    }
};

int main() {
    try {
        DesktopExample example;
        example.Run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
