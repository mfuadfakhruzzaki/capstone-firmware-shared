idf_component_register(
    SRCS ""
    INCLUDE_DIRS "."
    REQUIRES "driver" "esp_adc" "common_core"
)

target_link_libraries(${COMPONENT_LIB} INTERFACE "${CMAKE_CURRENT_LIST_DIR}/../../lib/libcommon_hal.a")
