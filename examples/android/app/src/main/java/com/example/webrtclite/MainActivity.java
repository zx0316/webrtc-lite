package com.example.webrtclite;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.util.Log;
import android.widget.Button;
import android.widget.TextView;
import androidx.annotation.Nullable;

/**
 * WebRTC Lite 主界面 - 参考官方 androidnativeapi 示例实现
 *
 * 功能：
 * - 创建/管理 PeerConnection
 * - SDP 协商 (Offer/Answer)
 * - ICE 候选交换
 * - 连接状态监控
 */
public class MainActivity extends Activity {

    private static final String TAG = "WebrtcLite-MainActivity";

    private @Nullable CallClient callClient;
    private TextView statusText;
    private Button createButton;
    private Button offerButton;
    private Button hangupButton;
    private Button destroyButton;

    // PeerConnection 句柄
    private long peerConnectionHandle = 0;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        Log.i(TAG, "onCreate: 初始化 webrtc-lite 示例应用");

        setContentView(R.layout.activity_main);

        // 加载原生库
        try {
            System.loadLibrary("webrtc-lite-android");
            Log.i(TAG, "Native library loaded successfully");
        } catch (UnsatisfiedLinkError e) {
            Log.e(TAG, "Failed to load native library", e);
        }

        // 初始化 UI 组件
        initViews();

        // 创建 CallClient 实例
        callClient = new CallClient(getApplicationContext());

        // 设置按钮事件监听器
        setupButtonListeners();
    }

    /**
     * 初始化视图组件
     */
    private void initViews() {
        statusText = findViewById(R.id.status_text);
        createButton = findViewById(R.id.btn_create_peer_connection);
        offerButton = findViewById(R.id.btn_create_offer);
        hangupButton = findViewById(R.id.btn_hangup);
        destroyButton = findViewById(R.id.btn_destroy);

        updateStatus("就绪 - 请创建 PeerConnection");
    }

    /**
     * 设置按钮点击监听器
     */
    private void setupButtonListeners() {
        // 创建 PeerConnection 按钮
        createButton.setOnClickListener(v -> {
            Log.i(TAG, "Creating PeerConnection...");
            if (peerConnectionHandle == 0) {
                peerConnectionHandle = callClient.createPeerConnection();
                if (peerConnectionHandle != 0) {
                    updateStatus("PeerConnection 已创建 (ID: " + peerConnectionHandle + ")");
                    enableCallButtons(true);
                    Log.i(TAG, "PeerConnection created successfully, handle=" + peerConnectionHandle);
                } else {
                    updateStatus("错误: 创建 PeerConnection 失败");
                    Log.e(TAG, "Failed to create PeerConnection");
                }
            } else {
                updateStatus("警告: PeerConnection 已存在");
                Log.w(TAG, "PeerConnection already exists");
            }
        });

        // 创建 Offer 按钮
        offerButton.setOnClickListener(v -> {
            if (peerConnectionHandle != 0) {
                Log.i(TAG, "Creating Offer...");
                updateStatus("正在创建 Offer...");

                callClient.createOffer(peerConnectionHandle, new CallClient.SdpCallback() {
                    @Override
                    public void onSdpCreated(CallClient.SessionDescription sdp) {
                        runOnUiThread(() -> {
                            updateStatus("Offer 已创建\n" +
                                    "Type: " + sdp.type + "\n" +
                                    "SDP:\n" + truncateString(sdp.sdp, 500));
                            Log.i(TAG, "Offer created successfully");
                        });
                    }

                    @Override
                    public void onError(String error) {
                        runOnUiThread(() -> {
                            updateStatus("错误: 创建 Offer 失败 - " + error);
                            Log.e(TAG, "Create offer failed: " + error);
                        });
                    }
                });
            } else {
                updateStatus("错误: 请先创建 PeerConnection");
                Log.e(TAG, "Cannot create offer: No PeerConnection");
            }
        });

        // 挂断按钮
        hangupButton.setOnClickListener(v -> {
            if (peerConnectionHandle != 0) {
                Log.i(TAG, "Hanging up...");
                callClient.hangup(peerConnectionHandle);
                updateStatus("已挂断连接");
                Log.i(TAG, "Hangup successful");
            } else {
                updateStatus("警告: 没有活动的连接");
            }
        });

        // 销毁 PeerConnection 按钮
        destroyButton.setOnClickListener(v -> {
            if (peerConnectionHandle != 0) {
                Log.i(TAG, "Destroying PeerConnection...");
                callClient.destroyPeerConnection(peerConnectionHandle);
                peerConnectionHandle = 0;
                updateStatus("PeerConnection 已销毁");
                enableCallButtons(false);
                Log.i(TAG, "PeerConnection destroyed");
            } else {
                updateStatus("警告: 没有 PeerConnection 可销毁");
            }
        });
    }

    /**
     * 更新状态文本
     */
    private void updateStatus(String message) {
        if (statusText != null) {
            statusText.setText(message);
        }
    }

    /**
     * 启用/禁用调用相关按钮
     */
    private void enableCallButtons(boolean enabled) {
        offerButton.setEnabled(enabled);
        hangupButton.setEnabled(enabled);
        destroyButton.setEnabled(enabled);
    }

    /**
     * 截断字符串用于显示
     */
    private static String truncateString(String str, int maxLength) {
        if (str == null) return "";
        return str.length() > maxLength ? str.substring(0, maxLength) + "\n..." : str;
    }

    @Override
    protected void onStart() {
        super.onStart();
        Log.i(TAG, "onStart: Activity starting");
    }

    @Override
    protected void onStop() {
        super.onStop();
        Log.i(TAG, "onStop: Activity stopping");

        // 清理资源
        if (peerConnectionHandle != 0) {
            callClient.hangup(peerConnectionHandle);
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        Log.i(TAG, "onDestroy: Activity destroying");

        // 销毁 CallClient
        if (callClient != null) {
            if (peerConnectionHandle != 0) {
                callClient.destroyPeerConnection(peerConnectionHandle);
                peerConnectionHandle = 0;
            }
            callClient.close();
            callClient = null;
        }

        Log.i(TAG, "Activity destroyed and resources cleaned up");
    }
}
