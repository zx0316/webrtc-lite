// iOS 示例 - 使用 webrtc-lite 库
#import <Foundation/Foundation.h>
#include "webrtc.h"
#include "peer_connection.h"

@interface WebrtcLiteExample : NSObject

@property (nonatomic, assign) webrtc_pc::PeerConnection* peerConnection;

- (instancetype)init;
- (void)createOffer;
- (void)cleanup;

@end

@implementation WebrtcLiteExample

- (instancetype)init {
    self = [super init];
    if (self) {
        _peerConnection = new webrtc_pc::PeerConnection();
        NSLog(@"[iOS Example] PeerConnection created");
    }
    return self;
}

- (void)createOffer {
    if (!_peerConnection) return;

    webrtc_pc::OfferAnswerOptions options;
    options.offer_to_receive_audio = true;
    options.offer_to_receive_video = true;

    _peerConnection->create_offer(options,
        [](const webrtc_pc::SessionDescriptionInit& desc) {
            NSLog(@"[iOS Example] Offer created:\n%s", desc.sdp.c_str());
        },
        [](const std::string& error) {
            NSLog(@"[iOS Example] Create offer failed: %s", error.c_str());
        });

    NSLog(@"[iOS Example] createOffer called");
}

- (void)cleanup {
    if (_peerConnection) {
        delete _peerConnection;
        _peerConnection = nullptr;
        NSLog(@"[iOS Example] PeerConnection destroyed");
    }
}

- (void)dealloc {
    [self cleanup];
}

@end

int main(int argc, const char * argv[]) {
    @autoreleasepool {
        NSLog(@"===========================================");
        NSLog(@"  webrtc-lite iOS Example");
        NSLog(@"===========================================");

        WebrtcLiteExample* example = [[WebrtcLiteExample alloc] init];

        // 创建 Offer
        [example createOffer];

        // 等待异步操作完成（实际应用中应该使用信号量或其他同步机制）
        [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:2.0]];

        // 清理
        [example cleanup];

        NSLog(@"===========================================");
        NSLog(@"  iOS Example completed!");
        NSLog(@"===========================================");
    }
    return 0;
}
