file(GLOB firmware "${CMAKE_CURRENT_LIST_DIR}/../../firmware/*.cpp")
idf_component_register(SRCS "board_esp.cpp" ${firmware}
                       PRIV_REQUIRES esp_lcd esp_driver_spi esp_driver_i2c esp_driver_ledc esp_driver_gpio esp_timer nvs_flash)
