#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class WifiLinkState {
    Disconnected,
    Connected,
    ConnectFailed,
};

enum class AppState {
    Boot,
    WifiConnecting,
    SessionOpening,
    Idle,
    Recording,
    Uploading,
    WaitingResult,
    ShowingText,
    Error,
};

struct AppConfig {
    std::string device_id;
    std::string firmware_version;
    std::string gateway_base_url;
    std::string gateway_token;
    std::string audio_format;
    uint32_t sample_rate = 16000;
};

struct SessionInfo {
    bool ready = false;
    std::string conversation_id;
    uint32_t expires_in = 0;
};

struct TaskInfo {
    std::string task_id;
    std::string status;
    std::string recognized_text;
    std::string reply_text;
    std::string error_message;
};

struct AudioCaptureBuffer {
    std::vector<int16_t> pcm_samples;
    bool button_pressed = false;
    bool capture_requested = false;
    bool capturing = false;
    bool capture_complete = false;
};

struct AppContext {
    AppConfig config;
    AppState state = AppState::Boot;
    WifiLinkState wifi_state = WifiLinkState::Disconnected;
    SessionInfo session;
    TaskInfo task;
    AudioCaptureBuffer audio_capture;
    bool wifi_ready = false;
    bool audio_ready = false;
    std::string last_error;
    uint32_t state_tick = 0;
};
