file(GLOB firmware "${CMAKE_CURRENT_LIST_DIR}/../../firmware/*.cpp")
idf_component_register(SRCS "board_esp.cpp" ${firmware}
                       PRIV_REQUIRES esp_lcd esp_driver_spi esp_driver_i2c esp_driver_ledc esp_driver_gpio esp_timer nvs_flash)

# The buddies' names, from names/names.txt
set(names "${CMAKE_CURRENT_LIST_DIR}/../../names")
idf_build_get_property(python PYTHON)
execute_process(COMMAND ${python} "${names}/names.py" "${CMAKE_CURRENT_BINARY_DIR}/given_names.h" COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${names}/names.txt" "${names}/names.py")
target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
