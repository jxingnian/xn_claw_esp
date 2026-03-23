#pragma once

#include "app_context.hpp"

class Esp32VoiceClient {
   public:
    bool open_session(const AppConfig& config, SessionInfo& session, std::string& error_message);
};
