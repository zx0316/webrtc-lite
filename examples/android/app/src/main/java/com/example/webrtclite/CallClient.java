package com.example.webrtclite;

import android.content.Context;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.Looper;
import android.util.Log;

/**
 * WebRTC Lite 调用客户端 - 参考官方 androidnativeapi 示例实现
 *
 * 功能：
 * - 管理原生 PeerConnection 生命周期
 * - 提供 SDP 协商接口 (Offer/Answer)
 * - 处理 ICE 候选交换
 * - 异步操作管理（使用独立线程）
 *
 * 使用方式：
 * <pre>
 *     CallClient client = new CallClient(context);
 *     long handle = client.createPeerConnection();
 *     client.createOffer(handle, onSuccess, onError);
 *     client.hangup(handle);
 *     client.destroyPeerConnection(handle);
 *     client.close();
 * </pre>
 */
public class CallClient {

    private static final String TAG = "WebrtcLite-CallClient";

    // 视频捕获参数（预留）
    private static final int CAPTURE_WIDTH = 640;
    private static final int CAPTURE_HEIGHT = 480;
    private static final int CAPTURE_FPS = 30;

    private final Context applicationContext;
    private final HandlerThread thread;
    private final Handler handler;
    private final Handler mainHandler;  // 主线程 Handler

    /**
     * SDP 描述回调接口
     */
    public interface SdpCallback {
        void onSdpCreated(SessionDescription sdp);
        void onError(String error);
    }

    /**
     * SessionDescription 数据类
     */
    public static class SessionDescription {
        public final String type;   // "offer", "answer", "pranswer"
        public final String sdp;    // SDP 内容

        public SessionDescription(String type, String sdp) {
            this.type = type;
            this.sdp = sdp;
        }

        @Override
        public String toString() {
            return "SessionDescription{type='" + type + "', sdp length=" + (sdp != null ? sdp.length() : 0) + "}";
        }
    }

    /**
     * 构造函数
     * @param context Application context
     */
    public CallClient(Context context) {
        this.applicationContext = context.getApplicationContext();

        // 创建专用线程用于处理原生调用
        this.thread = new HandlerThread(TAG + "-WorkerThread");
        thread.start();
        this.handler = new Handler(thread.getLooper());

        // 主线程 Handler（用于回调）
        this.mainHandler = new Handler(Looper.getMainLooper());

        Log.i(TAG, "CallClient initialized");
    }

    /**
     * 创建 PeerConnection
     * @return PeerConnection 句柄 (>0 表示成功，0 表示失败)
     */
    public long createPeerConnection() {
        Log.d(TAG, "createPeerConnection: Creating new PeerConnection");

        // 在工作线程中执行
        final long[] result = {0};
        handler.post(() -> {
            result[0] = nativeCreatePeerConnection();
        });

        // 等待结果（简化实现，实际应用应使用回调）
        try {
            Thread.sleep(100); // 给原生层一点时间初始化
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }

        if (result[0] > 0) {
            Log.i(TAG, "createPeerConnection: Success, handle=" + result[0]);
        } else {
            Log.e(TAG, "createPeerConnection: Failed to create PeerConnection");
        }

        return result[0];
    }

    /**
     * 创建 Offer（异步）
     * @param handle PeerConnection 句柄
     * @param callback 成功/失败回调
     */
    public void createOffer(long handle, SdpCallback callback) {
        if (handle <= 0) {
            if (callback != null) {
                callback.onError("Invalid PeerConnection handle: " + handle);
            }
            return;
        }

        Log.d(TAG, "createOffer: Creating offer for handle=" + handle);

        handler.post(() -> {
            try {
                nativeCreateOffer(handle,
                        (type, sdp) -> {
                            // 回调到主线程
                            if (callback != null) {
                                mainHandler.post(() -> {
                                    callback.onSdpCreated(new SessionDescription(type, sdp));
                                });
                            }
                        },
                        (error) -> {
                            // 回调到主线程
                            if (callback != null) {
                                mainHandler.post(() -> {
                                    callback.onError(error);
                                });
                            }
                        }
                );
            } catch (Exception e) {
                Log.e(TAG, "createOffer: Exception occurred", e);
                if (callback != null) {
                    callback.onError("Native exception: " + e.getMessage());
                }
            }
        });
    }

    /**
     * 创建 Answer（异步）
     * @param handle PeerConnection 句柄
     * @param remoteSdp 远端 Offer
     * @param callback 成功/失败回调
     */
    public void createAnswer(long handle, String remoteSdp, SdpCallback callback) {
        if (handle <= 0) {
            if (callback != null) {
                callback.onError("Invalid PeerConnection handle: " + handle);
            }
            return;
        }

        Log.d(TAG, "createAnswer: Creating answer for handle=" + handle);

        handler.post(() -> {
            try {
                nativeCreateAnswer(handle, remoteSdp,
                        (type, sdp) -> {
                            if (callback != null) {
                                mainHandler.post(() -> {
                                    callback.onSdpCreated(new SessionDescription(type, sdp));
                                });
                            }
                        },
                        (error) -> {
                            if (callback != null) {
                                mainHandler.post(() -> {
                                    callback.onError(error);
                                });
                            }
                        }
                );
            } catch (Exception e) {
                Log.e(TAG, "createAnswer: Exception occurred", e);
                if (callback != null) {
                    callback.onError("Native exception: " + e.getMessage());
                }
            }
        });
    }

    /**
     * 设置远端描述
     * @param handle PeerConnection 句柄
     * @param sdp SDP 内容
     * @param type 类型 ("offer" 或 "answer")
     */
    public void setRemoteDescription(long handle, String sdp, String type) {
        if (handle <= 0) {
            Log.e(TAG, "setRemoteDescription: Invalid handle");
            return;
        }

        Log.d(TAG, "setRemoteDescription: Setting for handle=" + handle);

        handler.post(() -> {
            nativeSetRemoteDescription(handle, sdp, type);
        });
    }

    /**
     * 添加 ICE 候选
     * @param handle PeerConnection 句柄
     * @param candidate ICE 候选字符串
     * @param sdpMid SDP mid
     * @param sdpMLineIndex M-line index
     */
    public void addIceCandidate(long handle, String candidate, String sdpMid, int sdpMLineIndex) {
        if (handle <= 0) {
            Log.e(TAG, "addIceCandidate: Invalid handle");
            return;
        }

        Log.d(TAG, "addIceCandidate: Adding candidate for handle=" + handle);

        handler.post(() -> {
            nativeAddIceCandidate(handle, candidate, sdpMid, sdpMLineIndex);
        });
    }

    /**
     * 挂断连接
     * @param handle PeerConnection 句柄
     */
    public void hangup(long handle) {
        if (handle <= 0) {
            Log.w(TAG, "hangup: Invalid or zero handle");
            return;
        }

        Log.i(TAG, "hangup: Hanging up connection handle=" + handle);

        handler.post(() -> {
            nativeHangup(handle);
        });
    }

    /**
     * 销毁 PeerConnection
     * @param handle PeerConnection 句柄
     */
    public void destroyPeerConnection(long handle) {
        if (handle <= 0) {
            Log.w(TAG, "destroyPeerConnection: Invalid or zero handle");
            return;
        }

        Log.i(TAG, "destroyPeerConnection: Destroying handle=" + handle);

        handler.post(() -> {
            nativeDestroyPeerConnection(handle);
        });
    }

    /**
     * 获取连接状态
     * @param handle PeerConnection 句柄
     * @return 连接状态码 (-1=错误, 0=new, 1=connecting, 2=connected, 3=disconnected, 4=failed, 5=closed)
     */
    public int getConnectionState(long handle) {
        if (handle <= 0) return -1;

        final int[] state = {-1};
        handler.post(() -> {
            state[0] = nativeGetConnectionState(handle);
        });

        // 简化实现
        try {
            Thread.sleep(50);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }

        return state[0];
    }

    /**
     * 获取信令状态
     * @param handle PeerConnection 句柄
     * @return 信令状态码
     */
    public int getSignalingState(long handle) {
        if (handle <= 0) return -1;

        final int[] state = {-1};
        handler.post(() -> {
            state[0] = nativeGetSignalingState(handle);
        });

        try {
            Thread.sleep(50);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }

        return state[0];
    }

    /**
     * 关闭 CallClient 并释放所有资源
     */
    public void close() {
        Log.i(TAG, "close: Shutting down CallClient");

        handler.post(() -> {
            nativeClose();
        });

        // 安全停止线程
        thread.quitSafely();
        try {
            thread.join(2000); // 等待最多 2 秒
        } catch (InterruptedException e) {
            Log.w(TAG, "close: Interrupted while waiting for thread to stop");
            thread.interrupt();
        }

        Log.i(TAG, "close: CallClient closed successfully");
    }

    // ==================== Native 方法声明 ====================

    private static native long nativeCreatePeerConnection();

    private static native void nativeCreateOffer(
            long handle,
            SdpSuccessCallback successCallback,
            SdpErrorCallback errorCallback);

    private static native void nativeCreateAnswer(
            long handle,
            String remoteSdp,
            SdpSuccessCallback successCallback,
            SdpErrorCallback errorCallback);

    private static native void nativeSetRemoteDescription(
            long handle,
            String sdp,
            String type);

    private static native void nativeAddIceCandidate(
            long handle,
            String candidate,
            String sdpMid,
            int sdpMLineIndex);

    private static native void nativeHangup(long handle);

    private static native void nativeDestroyPeerConnection(long handle);

    private static native int nativeGetConnectionState(long handle);

    private static native int nativeGetSignalingState(long handle);

    private static native void nativeClose();

    // ==================== Native 回调接口 ====================

    /**
     * SDP 创建成功回调接口（用于 Native 层回调 Java 层）
     */
    public interface SdpSuccessCallback {
        void onSdpReady(String type, String sdp);
    }

    /**
     * 错误回调接口（用于 Native 层回调 Java 层）
     */
    public interface SdpErrorCallback {
        void onError(String error);
    }
}
