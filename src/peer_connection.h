#ifndef PEER_CONNECTION_H
#define PEER_CONNECTION_H

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace webrtc_pc {

// ---------------------------------------------------------------------------
// Forward declarations
// ---------------------------------------------------------------------------
class MediaStreamTrack;
class MediaStream;
class RtpSender;
class RtpReceiver;
class RtpTransceiver;
class DataChannel;
class SessionDescription;
class IceCandidate;
class StatsReport;
class PeerConnection;

// ---------------------------------------------------------------------------
// Enums (mapped from WebIDL string enums)
// ---------------------------------------------------------------------------

enum class SdpType {
  Offer,
  Pranswer,
  Answer,
  Rollback
};

enum class SignalingState {
  Stable,
  HaveLocalOffer,
  HaveRemoteOffer,
  HaveLocalPranswer,
  HaveRemotePranswer,
  Closed
};

enum class IceGatheringState {
  New,
  Gathering,
  Complete
};

enum class IceConnectionState {
  New,
  Checking,
  Connected,
  Completed,
  Failed,
  Disconnected,
  Closed
};

enum class PeerConnectionState {
  New,
  Connecting,
  Connected,
  Disconnected,
  Failed,
  Closed
};

enum class IceTransportPolicy {
  All,
  Relay
};

enum class BundlePolicy {
  Balanced,
  MaxBundle,
  MaxCompat
};

enum class RtcpMuxPolicy {
  Require
};

// ---------------------------------------------------------------------------
// Data structures
// ---------------------------------------------------------------------------

struct IceServer {
  std::vector<std::string> urls;
  std::string username;
  std::string credential;
};

struct Configuration {
  std::vector<IceServer> ice_servers;
  IceTransportPolicy ice_transport_policy = IceTransportPolicy::All;
  BundlePolicy bundle_policy = BundlePolicy::Balanced;
  RtcpMuxPolicy rtcp_mux_policy = RtcpMuxPolicy::Require;
  std::string peer_identity;
};

struct OfferAnswerOptions {
  bool ice_restart = false;
  bool offer_to_receive_audio = false;
  bool offer_to_receive_video = false;
  bool voice_activity_detection = true;
};

struct SessionDescriptionInit {
  SdpType type;
  std::string sdp;
};

struct IceCandidateInit {
  std::string candidate;
  std::string sdp_mid;
  int sdp_mline_index = 0;
  std::string username_fragment;
};

struct DataChannelInit {
  bool ordered = true;
  int max_packet_life_time = -1;
  int max_retransmits = -1;
  std::string protocol;
  bool negotiated = false;
  int id = -1;
};

// ---------------------------------------------------------------------------
// Callback types (async operations / events)
// ---------------------------------------------------------------------------
using ErrorCallback = std::function<void(const std::string& error)>;
using SessionDescriptionCallback =
    std::function<void(const SessionDescriptionInit& desc)>;
using VoidCallback = std::function<void()>;
using IceCandidateCallback = std::function<void(const IceCandidateInit&)>;
using DataChannelCallback = std::function<void(std::shared_ptr<DataChannel>)>;
using StatsCallback = std::function<void(std::shared_ptr<StatsReport>)>;

// ---------------------------------------------------------------------------
// PeerConnection
// ---------------------------------------------------------------------------
class PeerConnection {
 public:
  explicit PeerConnection(const Configuration& configuration = Configuration());
  ~PeerConnection();

  // --- SDP operations ---
  void create_offer(const OfferAnswerOptions& options,
                    const SessionDescriptionCallback& on_success,
                    const ErrorCallback& on_failure);

  void create_answer(const OfferAnswerOptions& options,
                     const SessionDescriptionCallback& on_success,
                     const ErrorCallback& on_failure);

  void set_local_description(const SessionDescriptionInit& description,
                             const VoidCallback& on_success,
                             const ErrorCallback& on_failure);

  void set_remote_description(const SessionDescriptionInit& description,
                              const VoidCallback& on_success,
                              const ErrorCallback& on_failure);

  // --- ICE ---
  void add_ice_candidate(const IceCandidateInit& candidate,
                         const VoidCallback& on_success,
                         const ErrorCallback& on_failure);

  // --- Track / Transceiver ---
  std::shared_ptr<RtpSender> add_track(
      std::shared_ptr<MediaStreamTrack> track,
      const std::vector<std::shared_ptr<MediaStream>>& streams);

  void remove_track(std::shared_ptr<RtpSender> sender);

  std::vector<std::shared_ptr<RtpSender>> get_senders() const;
  std::vector<std::shared_ptr<RtpReceiver>> get_receivers() const;
  std::vector<std::shared_ptr<RtpTransceiver>> get_transceivers() const;

  std::shared_ptr<RtpTransceiver> add_transceiver(
      std::shared_ptr<MediaStreamTrack> track);
  std::shared_ptr<RtpTransceiver> add_transceiver(const std::string& kind);

  // --- DataChannel ---
  std::shared_ptr<DataChannel> create_data_channel(
      const std::string& label,
      const DataChannelInit& options = DataChannelInit());

  // --- Stats ---
  void get_stats(std::shared_ptr<MediaStreamTrack> selector,
                 const StatsCallback& on_success,
                 const ErrorCallback& on_failure);

  // --- Configuration ---
  Configuration get_configuration() const;
  void set_configuration(const Configuration& configuration);

  // --- State getters ---
  SignalingState signaling_state() const;
  IceGatheringState ice_gathering_state() const;
  IceConnectionState ice_connection_state() const;
  PeerConnectionState connection_state() const;

  // --- Description accessors ---
  std::shared_ptr<SessionDescription> local_description() const;
  std::shared_ptr<SessionDescription> remote_description() const;
  std::shared_ptr<SessionDescription> current_local_description() const;
  std::shared_ptr<SessionDescription> current_remote_description() const;
  std::shared_ptr<SessionDescription> pending_local_description() const;
  std::shared_ptr<SessionDescription> pending_remote_description() const;

  // --- Lifecycle ---
  void close();

  // -------------------------------------------------------------------------
  // Event handlers
  // -------------------------------------------------------------------------
  std::function<void()> on_negotiation_needed;
  std::function<void(const IceCandidateInit&)> on_ice_candidate;
  std::function<void()> on_ice_gathering_state_change;
  std::function<void()> on_ice_connection_state_change;
  std::function<void(std::shared_ptr<RtpTransceiver>)> on_track;
  std::function<void(std::shared_ptr<DataChannel>)> on_data_channel;
  std::function<void()> on_connection_state_change;
  std::function<void(SignalingState)> on_signaling_state_change;

 private:
  class Impl;
  std::unique_ptr<Impl> impl_;

  PeerConnection(const PeerConnection&) = delete;
  PeerConnection& operator=(const PeerConnection&) = delete;
};

// ---------------------------------------------------------------------------
// Supporting interfaces (stub declarations — implementations in other headers)
// ---------------------------------------------------------------------------
class SessionDescription {
 public:
  virtual ~SessionDescription() {}
  virtual SdpType type() const = 0;
  virtual std::string sdp() const = 0;
};

class IceCandidate {
 public:
  virtual ~IceCandidate() {}
  virtual std::string candidate() const = 0;
  virtual std::string sdp_mid() const = 0;
  virtual int sdp_mline_index() const = 0;
  virtual std::string username_fragment() const = 0;
};

class MediaStreamTrack {
 public:
  virtual ~MediaStreamTrack() {}
  virtual std::string kind() const = 0;
  virtual std::string id() const = 0;
};

class MediaStream {
 public:
  virtual ~MediaStream() {}
  virtual std::string id() const = 0;
  virtual std::vector<std::shared_ptr<MediaStreamTrack>> get_tracks() const = 0;
};

class RtpSender {
 public:
  virtual ~RtpSender() {}
  virtual std::shared_ptr<MediaStreamTrack> track() const = 0;
};

class RtpReceiver {
 public:
  virtual ~RtpReceiver() {}
  virtual std::shared_ptr<MediaStreamTrack> track() const = 0;
};

class RtpTransceiver {
 public:
  virtual ~RtpTransceiver() {}
  virtual std::shared_ptr<RtpSender> sender() const = 0;
  virtual std::shared_ptr<RtpReceiver> receiver() const = 0;
  virtual std::string mid() const = 0;
  virtual void stop() = 0;
};

class DataChannel {
 public:
  virtual ~DataChannel() {}
  virtual std::string label() const = 0;
  virtual bool ordered() const = 0;
  virtual void send(const std::string& data) = 0;
  virtual void close() = 0;

  std::function<void(const std::string&)> on_message;
  std::function<void()> on_open;
  std::function<void()> on_close;
  std::function<void(const std::string&)> on_error;
};

class StatsReport {
 public:
  virtual ~StatsReport() {}
};

// ---------------------------------------------------------------------------
// Version
// ---------------------------------------------------------------------------
const char* version();

}  // namespace webrtc_pc

#endif  // PEER_CONNECTION_H
