#include "app_config.hpp"

#include "sdkconfig.h"

AppConfig load_app_config() {
    AppConfig config;
    config.device_id = CONFIG_XN_DEVICE_ID;
    config.firmware_version = CONFIG_XN_FIRMWARE_VERSION;
    config.gateway_base_url = CONFIG_XN_GATEWAY_BASE_URL;
    config.gateway_token = CONFIG_XN_GATEWAY_TOKEN;
    config.audio_format = CONFIG_XN_AUDIO_FORMAT_PCM ? "pcm" : "pcm";
    config.sample_rate = CONFIG_XN_AUDIO_SAMPLE_RATE;
    return config;
}
