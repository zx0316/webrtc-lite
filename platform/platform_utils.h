#ifndef PLATFORM_UTILS_H
#define PLATFORM_UTILS_H

#include "../src/peer_connection.h"

namespace webrtc_pc {
namespace platform {

// ---------------------------------------------------------------------------
// 平台工具类（跨平台抽象层）
// ---------------------------------------------------------------------------
class PlatformUtils {
 public:
  // 初始化平台相关资源
  static void Initialize();

  // 清理平台资源
  static void Shutdown();

  // SDP 操作
  static SessionDescriptionInit CreateOffer(const OfferAnswerOptions& options);
  static SessionDescriptionInit CreateAnswer(const OfferAnswerOptions& options);
  static void SetLocalDescription(const SessionDescriptionInit& description);
  static void SetRemoteDescription(const SessionDescriptionInit& description);

  // ICE 操作
  static void AddIceCandidate(const IceCandidateInit& candidate);

  // Track/Transceiver 操作
  static std::shared_ptr<RtpSender> AddTrack(
      std::shared_ptr<MediaStreamTrack> track,
      const std::vector<std::shared_ptr<MediaStream>>& streams);
  static void RemoveTrack(std::shared_ptr<RtpSender> sender);

  // DataChannel 操作
  static std::shared_ptr<DataChannel> CreateDataChannel(
      const std::string& label,
      const DataChannelInit& options);

  // Stats 操作
  static std::shared_ptr<StatsReport> GetStats(
      std::shared_ptr<MediaStreamTrack> selector);

  // 关闭 PeerConnection
  static void ClosePeerConnection();

  // 获取平台信息
  static std::string GetPlatformName();
  static std::string GetPlatformVersion();

 private:
  static bool initialized_;
};

}  // namespace platform
}  // namespace webrtc_pc

#endif  // PLATFORM_UTILS_H
