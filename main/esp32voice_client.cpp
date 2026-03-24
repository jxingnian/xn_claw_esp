#include "esp32voice_client.hpp"

#include <cstring>
#include <memory>
#include <string>

extern "C" {
#include "cJSON.h"
#include "esp_http_client.h"
#include "mbedtls/base64.h"
}

namespace {
struct HttpResponseBuffer {
    std::string body;
};

esp_err_t http_event_handler(esp_http_client_event_t* event) {
    if (event == nullptr || event->user_data == nullptr) {
        return ESP_OK;
    }

    auto* buffer = static_cast<HttpResponseBuffer*>(event->user_data);
    if (event->event_id == HTTP_EVENT_ON_DATA && event->data != nullptr && event->data_len > 0) {
        buffer->body.append(static_cast<const char*>(event->data), event->data_len);
    }

    return ESP_OK;
}

std::string build_open_session_url(const AppConfig& config) {
    if (!config.gateway_base_url.empty() && config.gateway_base_url.back() == '/') {
        return config.gateway_base_url + "api/esp32/session/open";
    }

    return config.gateway_base_url + "/api/esp32/session/open";
}

std::string build_query_task_url(const AppConfig& config, const std::string& task_id) {
    std::string base =
        (!config.gateway_base_url.empty() && config.gateway_base_url.back() == '/')
            ? config.gateway_base_url.substr(0, config.gateway_base_url.size() - 1)
            : config.gateway_base_url;
    return base + "/api/esp32/tasks?taskId=" + task_id;
}

std::string build_create_task_url(const AppConfig& config) {
    if (!config.gateway_base_url.empty() && config.gateway_base_url.back() == '/') {
        return config.gateway_base_url + "api/esp32/tasks";
    }

    return config.gateway_base_url + "/api/esp32/tasks";
}

bool encode_audio_base64(const AudioCaptureBuffer& audio_capture,
                         std::string& base64_out,
                         std::string& error_message) {
    if (audio_capture.pcm_samples.empty()) {
        error_message = "audio buffer is empty";
        return false;
    }

    const unsigned char* input =
        reinterpret_cast<const unsigned char*>(audio_capture.pcm_samples.data());
    const size_t input_len = audio_capture.pcm_samples.size() * sizeof(int16_t);
    size_t output_len = 0;
    const size_t expected_len = ((input_len + 2) / 3) * 4 + 1;
    std::string encoded(expected_len, '\0');

    int ret = mbedtls_base64_encode(reinterpret_cast<unsigned char*>(encoded.data()),
                                    encoded.size(),
                                    &output_len,
                                    input,
                                    input_len);
    if (ret != 0) {
        error_message = "base64 encode failed";
        return false;
    }

    encoded.resize(output_len);
    base64_out.swap(encoded);
    error_message.clear();
    return true;
}
}  // namespace

bool Esp32VoiceClient::open_session(const AppConfig& config,
                                    SessionInfo& session,
                                    std::string& error_message) {
    if (config.device_id.empty()) {
        error_message = "device_id is empty";
        return false;
    }

    if (config.gateway_base_url.empty()) {
        error_message = "gateway_base_url is empty";
        return false;
    }

    if (config.gateway_token.empty()) {
        error_message =
            "gateway_token is empty; set CONFIG_XN_GATEWAY_TOKEN in menuconfig or sdkconfig";
        return false;
    }

    cJSON* root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "deviceId", config.device_id.c_str());
    cJSON_AddStringToObject(root, "firmwareVersion", config.firmware_version.c_str());

    std::unique_ptr<char, decltype(&cJSON_free)> request_body(
        cJSON_PrintUnformatted(root), &cJSON_free);
    cJSON_Delete(root);

    if (!request_body) {
        error_message = "build request json failed";
        return false;
    }

    HttpResponseBuffer response_buffer;
    std::string session_url = build_open_session_url(config);
    esp_http_client_config_t http_config = {};
    http_config.url = session_url.c_str();
    http_config.method = HTTP_METHOD_POST;
    http_config.timeout_ms = 10000;
    http_config.event_handler = http_event_handler;
    http_config.user_data = &response_buffer;

    esp_http_client_handle_t client = esp_http_client_init(&http_config);
    if (client == nullptr) {
        error_message = "esp_http_client_init failed";
        return false;
    }

    std::string auth_header = "Bearer " + config.gateway_token;
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Authorization", auth_header.c_str());
    esp_http_client_set_post_field(client, request_body.get(), static_cast<int>(strlen(request_body.get())));

    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK) {
        error_message = std::string("open_session http failed: ") + esp_err_to_name(err);
        esp_http_client_cleanup(client);
        return false;
    }

    int status_code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (status_code != 200) {
        error_message = "open_session status=" + std::to_string(status_code) + " body=" +
                        response_buffer.body;
        return false;
    }

    cJSON* response_root = cJSON_Parse(response_buffer.body.c_str());
    if (response_root == nullptr) {
        error_message = "parse response json failed";
        return false;
    }

    cJSON* ok = cJSON_GetObjectItemCaseSensitive(response_root, "ok");
    cJSON* session_node = cJSON_GetObjectItemCaseSensitive(response_root, "session");
    cJSON* conversation_id =
        session_node ? cJSON_GetObjectItemCaseSensitive(session_node, "conversationId") : nullptr;
    cJSON* expires_in =
        session_node ? cJSON_GetObjectItemCaseSensitive(session_node, "expiresIn") : nullptr;

    if (!cJSON_IsTrue(ok) || !cJSON_IsString(conversation_id) || !cJSON_IsNumber(expires_in)) {
        error_message = "response missing session fields";
        cJSON_Delete(response_root);
        return false;
    }

    session.ready = true;
    session.conversation_id = conversation_id->valuestring;
    session.expires_in = static_cast<uint32_t>(expires_in->valuedouble);
    error_message.clear();

    cJSON_Delete(response_root);
    return true;
}

bool Esp32VoiceClient::query_task(const AppConfig& config,
                                  TaskInfo& task,
                                  std::string& error_message) {
    if (config.gateway_base_url.empty()) {
        error_message = "gateway_base_url is empty";
        return false;
    }

    if (config.gateway_token.empty()) {
        error_message =
            "gateway_token is empty; set CONFIG_XN_GATEWAY_TOKEN in menuconfig or sdkconfig";
        return false;
    }

    if (task.task_id.empty()) {
        error_message = "task_id is empty";
        return false;
    }

    HttpResponseBuffer response_buffer;
    std::string task_url = build_query_task_url(config, task.task_id);
    esp_http_client_config_t http_config = {};
    http_config.url = task_url.c_str();
    http_config.method = HTTP_METHOD_GET;
    http_config.timeout_ms = 10000;
    http_config.event_handler = http_event_handler;
    http_config.user_data = &response_buffer;

    esp_http_client_handle_t client = esp_http_client_init(&http_config);
    if (client == nullptr) {
        error_message = "esp_http_client_init failed";
        return false;
    }

    std::string auth_header = "Bearer " + config.gateway_token;
    esp_http_client_set_header(client, "Authorization", auth_header.c_str());

    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK) {
        error_message = std::string("query_task http failed: ") + esp_err_to_name(err);
        esp_http_client_cleanup(client);
        return false;
    }

    int status_code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (status_code != 200) {
        error_message = "query_task status=" + std::to_string(status_code) + " body=" +
                        response_buffer.body;
        return false;
    }

    cJSON* response_root = cJSON_Parse(response_buffer.body.c_str());
    if (response_root == nullptr) {
        error_message = "parse query_task response json failed";
        return false;
    }

    cJSON* ok = cJSON_GetObjectItemCaseSensitive(response_root, "ok");
    cJSON* task_node = cJSON_GetObjectItemCaseSensitive(response_root, "task");
    cJSON* status = task_node ? cJSON_GetObjectItemCaseSensitive(task_node, "status") : nullptr;
    cJSON* recognized =
        task_node ? cJSON_GetObjectItemCaseSensitive(task_node, "recognizedText") : nullptr;
    cJSON* reply = task_node ? cJSON_GetObjectItemCaseSensitive(task_node, "replyText") : nullptr;
    cJSON* error_msg =
        task_node ? cJSON_GetObjectItemCaseSensitive(task_node, "errorMessage") : nullptr;

    if (!cJSON_IsTrue(ok) || !cJSON_IsString(status)) {
        error_message = "query_task response missing status";
        cJSON_Delete(response_root);
        return false;
    }

    task.status = status->valuestring;
    task.recognized_text = cJSON_IsString(recognized) ? recognized->valuestring : "";
    task.reply_text = cJSON_IsString(reply) ? reply->valuestring : "";
    task.error_message = cJSON_IsString(error_msg) ? error_msg->valuestring : "";
    error_message.clear();

    cJSON_Delete(response_root);
    return true;
}

bool Esp32VoiceClient::create_task(const AppConfig& config,
                                   const SessionInfo& session,
                                   const AudioCaptureBuffer& audio_capture,
                                   TaskInfo& task,
                                   std::string& error_message) {
    if (config.gateway_base_url.empty()) {
        error_message = "gateway_base_url is empty";
        return false;
    }

    if (config.gateway_token.empty()) {
        error_message =
            "gateway_token is empty; set CONFIG_XN_GATEWAY_TOKEN in menuconfig or sdkconfig";
        return false;
    }

    if (!session.ready || session.conversation_id.empty()) {
        error_message = "session is not ready";
        return false;
    }

    std::string audio_base64;
    if (!encode_audio_base64(audio_capture, audio_base64, error_message)) {
        return false;
    }

    cJSON* root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "deviceId", config.device_id.c_str());
    cJSON_AddStringToObject(root, "conversationId", session.conversation_id.c_str());
    cJSON_AddStringToObject(root, "audioFormat", config.audio_format.c_str());
    cJSON_AddNumberToObject(root, "sampleRate", config.sample_rate);
    cJSON_AddStringToObject(root, "fileName", "capture.pcm");
    cJSON_AddStringToObject(root, "audioBase64", audio_base64.c_str());

    std::unique_ptr<char, decltype(&cJSON_free)> request_body(
        cJSON_PrintUnformatted(root), &cJSON_free);
    cJSON_Delete(root);

    if (!request_body) {
        error_message = "build create_task json failed";
        return false;
    }

    HttpResponseBuffer response_buffer;
    std::string task_url = build_create_task_url(config);
    esp_http_client_config_t http_config = {};
    http_config.url = task_url.c_str();
    http_config.method = HTTP_METHOD_POST;
    http_config.timeout_ms = 20000;
    http_config.event_handler = http_event_handler;
    http_config.user_data = &response_buffer;

    esp_http_client_handle_t client = esp_http_client_init(&http_config);
    if (client == nullptr) {
        error_message = "esp_http_client_init failed";
        return false;
    }

    std::string auth_header = "Bearer " + config.gateway_token;
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Authorization", auth_header.c_str());
    esp_http_client_set_post_field(client, request_body.get(), static_cast<int>(strlen(request_body.get())));

    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK) {
        error_message = std::string("create_task http failed: ") + esp_err_to_name(err);
        esp_http_client_cleanup(client);
        return false;
    }

    int status_code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (status_code != 200) {
        error_message = "create_task status=" + std::to_string(status_code) + " body=" +
                        response_buffer.body;
        return false;
    }

    cJSON* response_root = cJSON_Parse(response_buffer.body.c_str());
    if (response_root == nullptr) {
        error_message = "parse create_task response json failed";
        return false;
    }

    cJSON* ok = cJSON_GetObjectItemCaseSensitive(response_root, "ok");
    cJSON* task_node = cJSON_GetObjectItemCaseSensitive(response_root, "task");
    cJSON* task_id = task_node ? cJSON_GetObjectItemCaseSensitive(task_node, "taskId") : nullptr;
    cJSON* status = task_node ? cJSON_GetObjectItemCaseSensitive(task_node, "status") : nullptr;

    if (!cJSON_IsTrue(ok) || !cJSON_IsString(task_id) || !cJSON_IsString(status)) {
        error_message = "create_task response missing fields";
        cJSON_Delete(response_root);
        return false;
    }

    task.task_id = task_id->valuestring;
    task.status = status->valuestring;
    task.recognized_text.clear();
    task.reply_text.clear();
    task.error_message.clear();
    error_message.clear();

    cJSON_Delete(response_root);
    return true;
}
