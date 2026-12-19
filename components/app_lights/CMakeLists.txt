idf_component_register(SRCS "app_lights.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_common
    PRIV_REQUIRES mosaico_module_interact mosaico_module_mgr freertos esp_timer log)
