#include "peer_connection.h"
#include "../platform/platform_utils.h"

#include <iostream>
#include <thread>
#include <algorithm>

namespace webrtc_pc {

// ---------------------------------------------------------------------------
// PeerConnection::Impl (PIMPL pattern)
// ---------------------------------------------------------------------------
class PeerConnection::Impl {
 public:
  explicit Impl(const Configuration& config)
      : configuration_(config),
        signaling_state_(SignalingState::Stable),
        ice_gathering_state_(IceGatheringState::New),
        ice_connection_state_(IceConnectionState::New),
        connection_state_(PeerConnectionState::New) {
    platform::PlatformUtils::Initialize();
  }

  ~Impl() {
    close();
    platform::PlatformUtils::Shutdown();
  }

  Configuration get_configuration() const { return configuration_; }

  void set_configuration(const Configuration& config) {
    if (signaling_state_ != SignalingState::Stable) {
      throw std::runtime_error("InvalidStateError: Cannot set configuration in current signaling state");
    }
    configuration_ = config;
  }

  SignalingState signaling_state() const { return signaling_state_; }
  IceGatheringState ice_gathering_state() const { return ice_gathering_state_; }
  IceConnectionState ice_connection_state() const { return ice_connection_state_; }
  PeerConnectionState connection_state() const { return connection_state_; }

  void create_offer(const OfferAnswerOptions& options,
                    const SessionDescriptionCallback& on_success,
                    const ErrorCallback& on_failure) {
    // 异步创建 offer
    std::thread([this, options, on_success, on_failure]() {
      try {
        auto desc = platform::PlatformUtils::CreateOffer(options);
        if (on_success) {
          on_success(desc);
        }
      } catch (const std::exception& e) {
        if (on_failure) {
          on_failure(e.what());
        }
      }
    }).detach();
  }

  void create_answer(const OfferAnswerOptions& options,
                     const SessionDescriptionCallback& on_success,
                     const ErrorCallback& on_failure) {
    // 异步创建 answer
    std::thread([this, options, on_success, on_failure]() {
      try {
        auto desc = platform::PlatformUtils::CreateAnswer(options);
        if (on_success) {
          on_success(desc);
        }
      } catch (const std::exception& e) {
        if (on_failure) {
          on_failure(e.what());
        }
      }
    }).detach();
  }

  void set_local_description(const SessionDescriptionInit& description,
                             const VoidCallback& on_success,
                             const ErrorCallback& on_failure) {
    std::thread([this, description, on_success, on_failure]() {
      try {
        platform::PlatformUtils::SetLocalDescription(description);
        local_description_ = std::make_shared<SessionDescriptionImpl>(description);
        update_signaling_state(SignalingState::Stable);
        if (on_success) {
          on_success();
        }
      } catch (const std::exception& e) {
        if (on_failure) {
          on_failure(e.what());
        }
      }
    }).detach();
  }

  void set_remote_description(const SessionDescriptionInit& description,
                              const VoidCallback& on_success,
                              const ErrorCallback& on_failure) {
    std::thread([this, description, on_success, on_failure]() {
      try {
        platform::PlatformUtils::SetRemoteDescription(description);
        remote_description_ = std::make_shared<SessionDescriptionImpl>(description);
        update_signaling_state(SignalingState::Stable);
        if (on_success) {
          on_success();
        }
      } catch (const std::exception& e) {
        if (on_failure) {
          on_failure(e.what());
        }
      }
    }).detach();
  }

  void add_ice_candidate(const IceCandidateInit& candidate,
                         const VoidCallback& on_success,
                         const ErrorCallback& on_failure) {
    std::thread([this, candidate, on_success, on_failure]() {
      try {
        platform::PlatformUtils::AddIceCandidate(candidate);
        if (on_success) {
          on_success();
        }
      } catch (const std::exception& e) {
        if (on_failure) {
          on_failure(e.what());
        }
      }
    }).detach();
  }

  std::shared_ptr<RtpSender> add_track(
      std::shared_ptr<MediaStreamTrack> track,
      const std::vector<std::shared_ptr<MediaStream>>& streams) {
    auto sender = platform::PlatformUtils::AddTrack(track, streams);
    senders_.push_back(sender);
    return sender;
  }

  void remove_track(std::shared_ptr<RtpSender> sender) {
    platform::PlatformUtils::RemoveTrack(sender);
    senders_.erase(
        std::remove(senders_.begin(), senders_.end(), sender),
        senders_.end());
  }

  std::vector<std::shared_ptr<RtpSender>> get_senders() const { return senders_; }
  std::vector<std::shared_ptr<RtpReceiver>> get_receivers() const { return receivers_; }
  std::vector<std::shared_ptr<RtpTransceiver>> get_transceivers() const { return transceivers_; }

  std::shared_ptr<DataChannel> create_data_channel(
      const std::string& label,
      const DataChannelInit& options) {
    auto channel = platform::PlatformUtils::CreateDataChannel(label, options);
    data_channels_.push_back(channel);
    return channel;
  }

  void get_stats(std::shared_ptr<MediaStreamTrack> selector,
                 const StatsCallback& on_success,
                 const ErrorCallback& on_failure) {
    std::thread([this, selector, on_success, on_failure]() {
      try {
        auto stats = platform::PlatformUtils::GetStats(selector);
        if (on_success) {
          on_success(stats);
        }
      } catch (const std::exception& e) {
        if (on_failure) {
          on_failure(e.what());
        }
      }
    }).detach();
  }

  std::shared_ptr<SessionDescription> local_description() const { return local_description_; }
  std::shared_ptr<SessionDescription> remote_description() const { return remote_description_; }
  std::shared_ptr<SessionDescription> current_local_description() const { return local_description_; }
  std::shared_ptr<SessionDescription> current_remote_description() const { return remote_description_; }
  std::shared_ptr<SessionDescription> pending_local_description() const { return nullptr; }
  std::shared_ptr<SessionDescription> pending_remote_description() const { return nullptr; }

  void close() {
    for (auto& channel : data_channels_) {
      channel->close();
    }
    data_channels_.clear();

    for (auto& transceiver : transceivers_) {
      transceiver->stop();
    }
    transceivers_.clear();

    connection_state_ = PeerConnectionState::Closed;
    signaling_state_ = SignalingState::Closed;
    ice_connection_state_ = IceConnectionState::Closed;

    platform::PlatformUtils::ClosePeerConnection();
  }

 private:
  void update_signaling_state(SignalingState new_state) {
    signaling_state_ = new_state;
  }

  Configuration configuration_;
  SignalingState signaling_state_;
  IceGatheringState ice_gathering_state_;
  IceConnectionState ice_connection_state_;
  PeerConnectionState connection_state_;

  std::shared_ptr<SessionDescription> local_description_;
  std::shared_ptr<SessionDescription> remote_description_;

  std::vector<std::shared_ptr<RtpSender>> senders_;
  std::vector<std::shared_ptr<RtpReceiver>> receivers_;
  std::vector<std::shared_ptr<RtpTransceiver>> transceivers_;
  std::vector<std::shared_ptr<DataChannel>> data_channels_;

  // SessionDescription 实现
  class SessionDescriptionImpl : public SessionDescription {
   public:
    explicit SessionDescriptionImpl(const SessionDescriptionInit& init)
        : type_(init.type), sdp_(init.sdp) {}
    SdpType type() const override { return type_; }
    std::string sdp() const override { return sdp_; }

   private:
    SdpType type_;
    std::string sdp_;
  };
};

// ---------------------------------------------------------------------------
// PeerConnection 公共接口
// ---------------------------------------------------------------------------

PeerConnection::PeerConnection(const Configuration& configuration)
    : impl_(std::make_unique<Impl>(configuration)) {}

PeerConnection::~PeerConnection() = default;

void PeerConnection::create_offer(
    const OfferAnswerOptions& options,
    const SessionDescriptionCallback& on_success,
    const ErrorCallback& on_failure) {
  impl_->create_offer(options, on_success, on_failure);
}

void PeerConnection::create_answer(
    const OfferAnswerOptions& options,
    const SessionDescriptionCallback& on_success,
    const ErrorCallback& on_failure) {
  impl_->create_answer(options, on_success, on_failure);
}

void PeerConnection::set_local_description(
    const SessionDescriptionInit& description,
    const VoidCallback& on_success,
    const ErrorCallback& on_failure) {
  impl_->set_local_description(description, on_success, on_failure);
}

void PeerConnection::set_remote_description(
    const SessionDescriptionInit& description,
    const VoidCallback& on_success,
    const ErrorCallback& on_failure) {
  impl_->set_remote_description(description, on_success, on_failure);
}

void PeerConnection::add_ice_candidate(
    const IceCandidateInit& candidate,
    const VoidCallback& on_success,
    const ErrorCallback& on_failure) {
  impl_->add_ice_candidate(candidate, on_success, on_failure);
}

std::shared_ptr<RtpSender> PeerConnection::add_track(
    std::shared_ptr<MediaStreamTrack> track,
    const std::vector<std::shared_ptr<MediaStream>>& streams) {
  return impl_->add_track(track, streams);
}

void PeerConnection::remove_track(std::shared_ptr<RtpSender> sender) {
  impl_->remove_track(sender);
}

std::vector<std::shared_ptr<RtpSender>> PeerConnection::get_senders() const {
  return impl_->get_senders();
}

std::vector<std::shared_ptr<RtpReceiver>> PeerConnection::get_receivers() const {
  return impl_->get_receivers();
}

std::vector<std::shared_ptr<RtpTransceiver>> PeerConnection::get_transceivers() const {
  return impl_->get_transceivers();
}

std::shared_ptr<RtpTransceiver> PeerConnection::add_transceiver(
    std::shared_ptr<MediaStreamTrack> track) {
  // TODO: 实现跨平台 add_transceiver
  return nullptr;
}

std::shared_ptr<RtpTransceiver> PeerConnection::add_transceiver(
    const std::string& kind) {
  // TODO: 实现跨平台 add_transceiver
  return nullptr;
}

std::shared_ptr<DataChannel> PeerConnection::create_data_channel(
    const std::string& label,
    const DataChannelInit& options) {
  return impl_->create_data_channel(label, options);
}

void PeerConnection::get_stats(std::shared_ptr<MediaStreamTrack> selector,
                               const StatsCallback& on_success,
                               const ErrorCallback& on_failure) {
  impl_->get_stats(selector, on_success, on_failure);
}

Configuration PeerConnection::get_configuration() const {
  return impl_->get_configuration();
}

void PeerConnection::set_configuration(const Configuration& configuration) {
  impl_->set_configuration(configuration);
}

SignalingState PeerConnection::signaling_state() const {
  return impl_->signaling_state();
}

IceGatheringState PeerConnection::ice_gathering_state() const {
  return impl_->ice_gathering_state();
}

IceConnectionState PeerConnection::ice_connection_state() const {
  return impl_->ice_connection_state();
}

PeerConnectionState PeerConnection::connection_state() const {
  return impl_->connection_state();
}

std::shared_ptr<SessionDescription> PeerConnection::local_description() const {
  return impl_->local_description();
}

std::shared_ptr<SessionDescription> PeerConnection::remote_description() const {
  return impl_->remote_description();
}

std::shared_ptr<SessionDescription> PeerConnection::current_local_description() const {
  return impl_->current_local_description();
}

std::shared_ptr<SessionDescription> PeerConnection::current_remote_description() const {
  return impl_->current_remote_description();
}

std::shared_ptr<SessionDescription> PeerConnection::pending_local_description() const {
  return impl_->pending_local_description();
}

std::shared_ptr<SessionDescription> PeerConnection::pending_remote_description() const {
  return impl_->pending_remote_description();
}

void PeerConnection::close() {
  impl_->close();
}

// ---------------------------------------------------------------------------
// Version
// ---------------------------------------------------------------------------
const char* version() {
  return "1.0.0";
}

}  // namespace webrtc_pc
