#pragma once

#include <cstdint>
#include <string>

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
    std::string device_id = "esp32-dev-01";
    std::string firmware_version = "dev";
    std::string gateway_base_url = "http://192.168.4.1:18789";
    std::string gateway_token;
    std::string audio_format = "pcm";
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

struct AppContext {
    AppConfig config;
    AppState state = AppState::Boot;
    WifiLinkState wifi_state = WifiLinkState::Disconnected;
    SessionInfo session;
    TaskInfo task;
    bool wifi_ready = false;
    bool audio_ready = false;
    std::string last_error;
    uint32_t state_tick = 0;
};
