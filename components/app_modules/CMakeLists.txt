idf_component_register(SRCS "app_modules.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_common
    PRIV_REQUIRES mosaico_module_mgr log)
