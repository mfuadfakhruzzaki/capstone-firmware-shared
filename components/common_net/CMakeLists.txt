idf_component_register(
    SRCS ""
    INCLUDE_DIRS "."
    REQUIRES "esp_wifi" "nvs_flash" "mqtt" "json" "common_core"
)

target_link_libraries(${COMPONENT_LIB} INTERFACE "${CMAKE_CURRENT_LIST_DIR}/../../lib/libcommon_net.a")
