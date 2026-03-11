idf_component_register(
    SRCS ""
    INCLUDE_DIRS "."
    REQUIRES ""
)

target_link_libraries(${COMPONENT_LIB} INTERFACE "${CMAKE_CURRENT_LIST_DIR}/../../lib/libcommon_core.a")
