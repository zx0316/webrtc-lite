#include "platform_utils.h"

#include <iostream>
#include <stdexcept>

#ifdef PLATFORM_ANDROID
#include <android/log.h>
#endif

#ifdef PLATFORM_IOS
#import <Foundation/Foundation.h>
#endif

#ifdef PLATFORM_HARMONYOS
#include <hilog/log.h>
#endif

namespace webrtc_pc {
namespace platform {

bool PlatformUtils::initialized_ = false;

void PlatformUtils::Initialize() {
  if (initialized_) return;

  std::cout << "[webrtc-lite] Initializing on " << GetPlatformName() << "..."
            << std::endl;

  // 平台特定初始化
#if defined(PLATFORM_ANDROID)
  __android_log_print(ANDROID_LOG_INFO, "webrtc-lite",
                      "Initializing on Android");
#elif defined(PLATFORM_IOS)
  NSLog(@"[webrtc-lite] Initializing on iOS");
#elif defined(PLATFORM_HARMONYOS)
  OH_LOG_INFO(LOG_APP, "Initializing on HarmonyOS");
#elif defined(PLATFORM_WINDOWS)
  // Windows 特定初始化
  WSADATA wsaData;
  WSAStartup(MAKEWORD(2, 2), &wsaData);
#elif defined(PLATFORM_MACOS)
  // macOS 特定初始化
#elif defined(PLATFORM_LINUX)
  // Linux 特定初始化
#endif

  initialized_ = true;
}

void PlatformUtils::Shutdown() {
  if (!initialized_) return;

  std::cout << "[webrtc-lite] Shutting down..." << std::endl;

#if defined(PLATFORM_WINDOWS)
  WSACleanup();
#endif

  initialized_ = false;
}

SessionDescriptionInit PlatformUtils::CreateOffer(const OfferAnswerOptions& options) {
  SessionDescriptionInit desc;
  desc.type = SdpType::Offer;

  // 平台特定的 SDP 生成逻辑
#if defined(PLATFORM_ANDROID)
  __android_log_print(ANDROID_LOG_DEBUG, "webrtc-lite", "Creating offer (Android)");
#elif defined(PLATFORM_IOS)
  NSLog(@"[webrtc-lite] Creating offer (iOS)");
#elif defined(PLATFORM_HARMONYOS)
  OH_LOG_DEBUG(LOG_APP, "Creating offer (HarmonyOS)");
#else
  std::cout << "[webrtc-lite] Creating offer (" << GetPlatformName() << ")"
            << std::endl;
#endif

  desc.sdp = "v=0\r\n"
             "o=- 0 0 IN IP4 127.0.0.1\r\n"
             "s=-\r\n"
             "t=0 0\r\n"
             "m=application 9 DTLS/SCTP 5000\r\n";

  return desc;
}

SessionDescriptionInit PlatformUtils::CreateAnswer(const OfferAnswerOptions& options) {
  SessionDescriptionInit desc;
  desc.type = SdpType::Answer;

  // 平台特定的 Answer 生成逻辑
  std::cout << "[webrtc-lite] Creating answer (" << GetPlatformName() << ")"
            << std::endl;

  desc.sdp = "v=0\r\n"
             "o=- 0 0 IN IP4 127.0.0.1\r\n"
             "s=-\r\n"
             "t=0 0\r\n"
             "m=application 9 DTLS/SCTP 5000\r\n";

  return desc;
}

void PlatformUtils::SetLocalDescription(const SessionDescriptionInit& description) {
  std::cout << "[webrtc-lite] Setting local description (type="
            << static_cast<int>(description.type) << ")" << std::endl;
  // 平台特定实现
}

void PlatformUtils::SetRemoteDescription(const SessionDescriptionInit& description) {
  std::cout << "[webrtc-lite] Setting remote description (type="
            << static_cast<int>(description.type) << ")" << std::endl;
  // 平台特定实现
}

void PlatformUtils::AddIceCandidate(const IceCandidateInit& candidate) {
  std::cout << "[webrtc-lite] Adding ICE candidate: " << candidate.candidate
            << std::endl;
  // 平台特定实现
}

std::shared_ptr<RtpSender> PlatformUtils::AddTrack(
    std::shared_ptr<MediaStreamTrack> track,
    const std::vector<std::shared_ptr<MediaStream>>& streams) {
  std::cout << "[webrtc-lite] Adding track: " << track->id()
            << " (kind=" << track->kind() << ")" << std::endl;
  // 返回平台特定的 RtpSender 实现
  return nullptr;  // TODO: 实现具体平台 RtpSender
}

void PlatformUtils::RemoveTrack(std::shared_ptr<RtpSender> sender) {
  std::cout << "[webrtc-lite] Removing track" << std::endl;
  // 平台特定实现
}

std::shared_ptr<DataChannel> PlatformUtils::CreateDataChannel(
    const std::string& label,
    const DataChannelInit& options) {
  std::cout << "[webrtc-lite] Creating data channel: " << label << std::endl;
  // 返回平台特定的 DataChannel 实现
  return nullptr;  // TODO: 实现具体平台 DataChannel
}

std::shared_ptr<StatsReport> PlatformUtils::GetStats(
    std::shared_ptr<MediaStreamTrack> selector) {
  std::cout << "[webrtc-lite] Getting stats" << std::endl;
  // 返回平台特定的 StatsReport
  return nullptr;  // TODO: 实现具体平台 StatsReport
}

void PlatformUtils::ClosePeerConnection() {
  std::cout << "[webrtc-lite] Closing peer connection" << std::endl;
  // 平台特定清理
}

std::string PlatformUtils::GetPlatformName() {
#if defined(PLATFORM_ANDROID)
  return "Android";
#elif defined(PLATFORM_IOS)
  return "iOS";
#elif defined(PLATFORM_HARMONYOS)
  return "HarmonyOS";
#elif defined(PLATFORM_WINDOWS)
  return "Windows";
#elif defined(PLATFORM_MACOS)
  return "macOS";
#elif defined(PLATFORM_LINUX)
  return "Linux";
#else
  return "Unknown";
#endif
}

std::string PlatformUtils::GetPlatformVersion() {
#if defined(PLATFORM_ANDROID)
  return std::to_string(ANDROID_API);
#elif defined(PLATFORM_IOS)
  return "12.0+";
#elif defined(PLATFORM_HARMONYOS)
  return "3.0+";
#elif defined(PLATFORM_WINDOWS)
  return "10+";
#elif defined(PLATFORM_MACOS)
  return "10.15+";
#elif defined(PLATFORM_LINUX)
  return "Generic";
#else
  return "Unknown";
#endif
}

}  // namespace platform
}  // namespace webrtc_pc
