#pragma once

#include "app_context.hpp"

class Esp32VoiceClient {
   public:
    bool open_session(const AppConfig& config, SessionInfo& session, std::string& error_message);
    bool create_task(const AppConfig& config,
                     const SessionInfo& session,
                     const AudioCaptureBuffer& audio_capture,
                     TaskInfo& task,
                     std::string& error_message);
    bool query_task(const AppConfig& config, TaskInfo& task, std::string& error_message);
};
