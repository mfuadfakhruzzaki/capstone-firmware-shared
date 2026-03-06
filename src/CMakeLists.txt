# Detect build environment from compile definitions (-D ROLE_xxx)
if(DEFINED ROLE_NEST)
    set(NODE_DIR "node_nest")
    set(NODE_SRCS "main.c")
    set(NODE_REQUIRES "common_hal" "common_net" "common_core")
    message(STATUS "Building NEST node")
    
elseif(DEFINED ROLE_GATEWAY)
    set(NODE_DIR "node_gateway")
    set(NODE_SRCS "main.c" "gateway_task.c")
    set(NODE_REQUIRES "common_net" "common_core")
    message(STATUS "Building GATEWAY node")
    
elseif(DEFINED ROLE_PUMP)
    set(NODE_DIR "node_pump")
    set(NODE_SRCS "main.c")
    set(NODE_REQUIRES "common_hal" "common_net" "common_core")
    message(STATUS "Building PUMP node")
    
elseif(DEFINED ROLE_LMB)
    set(NODE_DIR "node_lmb")
    set(NODE_SRCS "main.c")
    set(NODE_REQUIRES "common_hal" "common_net" "common_core")
    message(STATUS "Building LMB node")
    

    
else()
    # Default to gateway if no role specified
    set(NODE_DIR "node_gateway")
    set(NODE_SRCS "main.c" "gateway_task.c")
    set(NODE_REQUIRES "common_net" "common_core")
    message(WARNING "No ROLE defined, defaulting to GATEWAY")
endif()

# Build source list with full paths
set(SRCS "")
foreach(src ${NODE_SRCS})
    list(APPEND SRCS "${NODE_DIR}/${src}")
endforeach()

message(STATUS "Node directory: ${NODE_DIR}")
message(STATUS "Source files: ${SRCS}")
message(STATUS "Component requirements: ${NODE_REQUIRES}")

# Register component
idf_component_register(
    SRCS ${SRCS}
    INCLUDE_DIRS "${NODE_DIR}"
    REQUIRES ${NODE_REQUIRES}
)

