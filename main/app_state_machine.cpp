#include "app_state_machine.hpp"

#include "esp_log.h"

namespace {
constexpr const char* kTag = "xn_esp_claw";

const char* state_name(AppState state) {
    switch (state) {
        case AppState::Boot:
            return "BOOT";
        case AppState::WifiConnecting:
            return "WIFI_CONNECTING";
        case AppState::SessionOpening:
            return "SESSION_OPENING";
        case AppState::Idle:
            return "IDLE";
        case AppState::Recording:
            return "RECORDING";
        case AppState::Uploading:
            return "UPLOADING";
        case AppState::WaitingResult:
            return "WAITING_RESULT";
        case AppState::ShowingText:
            return "SHOWING_TEXT";
        case AppState::Error:
            return "ERROR";
    }

    return "UNKNOWN";
}
}  // namespace

AppStateMachine::AppStateMachine(AppContext& context) : context_(context) {}

void AppStateMachine::start() { switch_to(AppState::Boot); }

void AppStateMachine::step() {
    context_.state_tick += 1;

    switch (context_.state) {
        case AppState::Boot:
            handle_boot();
            break;
        case AppState::WifiConnecting:
            handle_wifi_connecting();
            break;
        case AppState::SessionOpening:
            handle_session_opening();
            break;
        case AppState::Idle:
            handle_idle();
            break;
        case AppState::Recording:
            handle_recording();
            break;
        case AppState::Uploading:
            handle_uploading();
            break;
        case AppState::WaitingResult:
            handle_waiting_result();
            break;
        case AppState::ShowingText:
            handle_showing_text();
            break;
        case AppState::Error:
            handle_error();
            break;
    }
}

void AppStateMachine::switch_to(AppState next_state) {
    if (context_.state == next_state && context_.state_tick != 0) {
        return;
    }

    ESP_LOGI(kTag, "state: %s -> %s", state_name(context_.state), state_name(next_state));
    context_.state = next_state;
    context_.state_tick = 0;
}

void AppStateMachine::handle_boot() {
    std::string error_message;
    if (!platform_.init(context_, error_message)) {
        context_.last_error = error_message;
        switch_to(AppState::Error);
        return;
    }

    ESP_LOGI(kTag, "boot: platform ready");
    switch_to(AppState::WifiConnecting);
}

void AppStateMachine::handle_wifi_connecting() {
    if (context_.state_tick == 1) {
        ESP_LOGI(kTag, "wifi: waiting for connection");
    }

    switch (context_.wifi_state) {
        case WifiLinkState::Connected:
            switch_to(AppState::SessionOpening);
            return;
        case WifiLinkState::ConnectFailed:
            context_.last_error = "wifi connect failed";
            switch_to(AppState::Error);
            return;
        case WifiLinkState::Disconnected:
            return;
    }
}

void AppStateMachine::handle_session_opening() {
    std::string error_message;
    if (!voice_client_.open_session(context_.config, context_.session, error_message)) {
        context_.last_error = error_message;
        switch_to(AppState::Error);
        return;
    }

    ESP_LOGI(kTag,
             "session ready: conversation_id=%s expires_in=%lu",
             context_.session.conversation_id.c_str(),
             static_cast<unsigned long>(context_.session.expires_in));
    switch_to(AppState::Idle);
}

void AppStateMachine::handle_idle() {
    if (context_.state_tick == 1) {
        ESP_LOGI(kTag, "idle: waiting for input");
    }

    if (context_.audio_capture.button_pressed) {
        context_.audio_capture.button_pressed = false;
        switch_to(AppState::Recording);
    }
}

void AppStateMachine::handle_recording() {
    if (context_.state_tick == 1) {
        std::string error_message;
        if (!platform_.start_capture(context_, error_message)) {
            context_.last_error = error_message;
            switch_to(AppState::Error);
            return;
        }

        ESP_LOGI(kTag, "recording: waiting for gpio0 release");
        return;
    }

    if (context_.audio_capture.capture_complete) {
        ESP_LOGI(kTag,
                 "recording complete: %u samples",
                 static_cast<unsigned>(context_.audio_capture.pcm_samples.size()));
        switch_to(AppState::Uploading);
    }
}

void AppStateMachine::handle_uploading() {
    std::string error_message;
    if (!voice_client_.create_task(
            context_.config, context_.session, context_.audio_capture, context_.task, error_message)) {
        context_.last_error = error_message;
        switch_to(AppState::Error);
        return;
    }

    ESP_LOGI(kTag,
             "task created: task_id=%s status=%s",
             context_.task.task_id.c_str(),
             context_.task.status.c_str());
    switch_to(AppState::WaitingResult);
}

void AppStateMachine::handle_waiting_result() {
    if (context_.state_tick % 10 != 1) {
        return;
    }

    std::string error_message;
    if (!voice_client_.query_task(context_.config, context_.task, error_message)) {
        context_.last_error = error_message;
        switch_to(AppState::Error);
        return;
    }

    ESP_LOGI(kTag, "task polling: status=%s", context_.task.status.c_str());
    if (context_.task.status == "ready") {
        switch_to(AppState::ShowingText);
        return;
    }

    if (context_.task.status == "failed") {
        context_.last_error = context_.task.error_message.empty() ? "task failed"
                                                                  : context_.task.error_message;
        switch_to(AppState::Error);
    }
}

void AppStateMachine::handle_showing_text() {
    if (context_.state_tick == 1) {
        ESP_LOGI(kTag, "recognized: %s", context_.task.recognized_text.c_str());
        ESP_LOGI(kTag, "reply: %s", context_.task.reply_text.c_str());
    }

    if (context_.state_tick > 20) {
        switch_to(AppState::Idle);
    }
}

void AppStateMachine::handle_error() {
    if (context_.state_tick == 1) {
        ESP_LOGE(kTag, "error: %s", context_.last_error.c_str());
    }
}
