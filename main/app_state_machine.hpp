#pragma once

#include "app_context.hpp"
#include "app_platform.hpp"
#include "esp32voice_client.hpp"

class AppStateMachine {
   public:
    explicit AppStateMachine(AppContext& context);

    void start();
    void step();

   private:
    void switch_to(AppState next_state);
    void handle_boot();
    void handle_wifi_connecting();
    void handle_session_opening();
    void handle_idle();
    void handle_recording();
    void handle_uploading();
    void handle_waiting_result();
    void handle_showing_text();
    void handle_error();

    AppContext& context_;
    AppPlatform platform_;
    Esp32VoiceClient voice_client_;
};
