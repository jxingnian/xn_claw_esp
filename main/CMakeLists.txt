idf_component_register(SRCS
                       "app_config.cpp"
                       "app_main.cpp"
                       "app_platform.cpp"
                       "app_state_machine.cpp"
                       "esp32voice_client.cpp"
                       "audio_app/audio_config_app.c"
                       PRIV_REQUIRES spi_flash esp_http_client json xn_web_wifi_manger xn_audio_manager
                       INCLUDE_DIRS "" "audio_app")
