// Windows 示例 - 使用 webrtc-lite 库
#include <iostream>
#include <windows.h>

#include "webrtc.h"
#include "peer_connection.h"

using namespace webrtc_pc;

class Win32Example {
public:
    void Run() {
        std::cout << "===========================================" << std::endl;
        std::cout << "  webrtc-lite Windows Example" << std::endl;
        std::cout << "===========================================" << std::endl;

        // 创建 PeerConnection
        PeerConnection pc;
        std::cout << "\n[Windows] PeerConnection created" << std::endl;
        std::cout << "[Windows] Version: " << version() << std::endl;

        // 创建 Offer
        OfferAnswerOptions options;
        options.offer_to_receive_audio = true;
        options.offer_to_receive_video = true;

        std::cout << "\n[Windows] Creating offer..." << std::endl;

        pc.create_offer(options,
            [](const SessionDescriptionInit& desc) {
                std::cout << "\n[Windows] Offer created:" << std::endl;
                std::cout << desc.sdp << std::endl;
            },
            [](const std::string& error) {
                std::cerr << "[Windows] Create offer failed: " << error << std::endl;
            });

        // 等待异步操作完成
        Sleep(2000);

        // 显示状态
        std::cout << "\n[Windows] Signaling State: "
                  << static_cast<int>(pc.signaling_state()) << std::endl;
        std::cout << "[Windows] Connection State: "
                  << static_cast<int>(pc.connection_state()) << std::endl;

        // 关闭
        pc.close();
        std::cout << "\n[Windows] PeerConnection closed" << std::endl;

        std::cout << "\n===========================================" << std::endl;
        std::cout << "  Windows Example completed!" << std::endl;
        std::cout << "===========================================" << std::endl;
    }
};

int main() {
    try {
        Win32Example example;
        example.Run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
