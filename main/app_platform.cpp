#include "app_platform.hpp"

extern "C" {
#include "audio_config_app.h"
#include "audio_manager.h"
#include "xn_wifi_manage.h"
}

#include "esp_err.h"

namespace {
AppContext* s_context = nullptr;

void wifi_event_cb(wifi_manage_state_t state) {
    if (s_context == nullptr) {
        return;
    }

    switch (state) {
        case WIFI_MANAGE_STATE_CONNECTED:
            s_context->wifi_state = WifiLinkState::Connected;
            break;
        case WIFI_MANAGE_STATE_CONNECT_FAILED:
            s_context->wifi_state = WifiLinkState::ConnectFailed;
            break;
        case WIFI_MANAGE_STATE_DISCONNECTED:
        default:
            s_context->wifi_state = WifiLinkState::Disconnected;
            break;
    }
}

void audio_event_cb(const audio_mgr_event_t* event, void* user_ctx) {
    auto* context = static_cast<AppContext*>(user_ctx);
    if (context == nullptr || event == nullptr) {
        return;
    }

    switch (event->type) {
        case AUDIO_MGR_EVENT_BUTTON_TRIGGER:
            context->audio_capture.pcm_samples.clear();
            context->audio_capture.capture_requested = true;
            context->audio_capture.capture_complete = false;
            break;
        case AUDIO_MGR_EVENT_VAD_START:
            if (context->audio_capture.capture_requested) {
                context->audio_capture.capturing = true;
            }
            break;
        case AUDIO_MGR_EVENT_BUTTON_RELEASE:
        case AUDIO_MGR_EVENT_VAD_END:
            if (context->audio_capture.capturing) {
                context->audio_capture.capturing = false;
                context->audio_capture.capture_requested = false;
                context->audio_capture.capture_complete = true;
            }
            break;
        default:
            break;
    }
}

void audio_record_cb(const int16_t* pcm_data, size_t sample_count, void* user_ctx) {
    auto* context = static_cast<AppContext*>(user_ctx);
    if (context == nullptr || pcm_data == nullptr || sample_count == 0) {
        return;
    }

    if (!context->audio_capture.capturing) {
        return;
    }

    context->audio_capture.pcm_samples.insert(
        context->audio_capture.pcm_samples.end(), pcm_data, pcm_data + sample_count);
}
}  // namespace

bool AppPlatform::init(AppContext& context, std::string& error_message) {
    if (!context.wifi_ready) {
        s_context = &context;

        wifi_manage_config_t wifi_cfg = WIFI_MANAGE_DEFAULT_CONFIG();
        wifi_cfg.wifi_event_cb = wifi_event_cb;

        esp_err_t wifi_ret = wifi_manage_init(&wifi_cfg);
        if (wifi_ret != ESP_OK) {
            error_message = std::string("wifi_manage_init failed: ") + esp_err_to_name(wifi_ret);
            return false;
        }
        context.wifi_ready = true;
    }

    if (!context.audio_ready) {
        audio_mgr_config_t audio_cfg;
        audio_config_app_build(&audio_cfg, audio_event_cb, &context);

        esp_err_t audio_ret = audio_manager_init(&audio_cfg);
        if (audio_ret != ESP_OK) {
            error_message = std::string("audio_manager_init failed: ") + esp_err_to_name(audio_ret);
            return false;
        }

        audio_manager_set_record_callback(audio_record_cb, &context);

        audio_ret = audio_manager_start();
        if (audio_ret != ESP_OK) {
            error_message = std::string("audio_manager_start failed: ") + esp_err_to_name(audio_ret);
            return false;
        }

        context.audio_ready = true;
    }

    error_message.clear();
    return true;
}

bool AppPlatform::start_capture(AppContext& context, std::string& error_message) {
    context.audio_capture.pcm_samples.clear();
    context.audio_capture.capture_requested = false;
    context.audio_capture.capturing = false;
    context.audio_capture.capture_complete = false;

    esp_err_t ret = audio_manager_trigger_conversation();
    if (ret != ESP_OK) {
        error_message = std::string("audio_manager_trigger_conversation failed: ") +
                        esp_err_to_name(ret);
        return false;
    }

    error_message.clear();
    return true;
}
