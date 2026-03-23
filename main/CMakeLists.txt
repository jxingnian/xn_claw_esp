idf_component_register(SRCS
                       "app_main.cpp"
                       "app_state_machine.cpp"
                       "esp32voice_client.cpp"
                       PRIV_REQUIRES spi_flash
                       INCLUDE_DIRS "")
