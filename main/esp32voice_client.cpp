#include "esp32voice_client.hpp"

bool Esp32VoiceClient::open_session(const AppConfig& config,
                                    SessionInfo& session,
                                    std::string& error_message) {
    if (config.device_id.empty()) {
        error_message = "device_id is empty";
        return false;
    }

    session.ready = true;
    session.conversation_id = "conv_" + config.device_id;
    session.expires_in = 3600;
    error_message.clear();
    return true;
}
