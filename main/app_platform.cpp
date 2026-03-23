#include "app_platform.hpp"

extern "C" {
#include "audio_config_app.h"
#include "audio_manager.h"
#include "xn_wifi_manage.h"
}

#include "esp_err.h"

namespace {
void audio_event_cb(const audio_mgr_event_t* event, void* user_ctx) {
    (void)event;
    (void)user_ctx;
}
}  // namespace

bool AppPlatform::init(AppContext& context, std::string& error_message) {
    if (!context.wifi_ready) {
        esp_err_t wifi_ret = wifi_manage_init(nullptr);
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
