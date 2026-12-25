idf_component_register(SRCS "hd_main.cpp" "crow.c" "network.cpp" INCLUDE_DIRS "." "../../skydar")
# Give connected builds a distinct compiler cache key even on incremental builds.
if(SKYDAR_CONNECT)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/local.h")
        message(FATAL_ERROR "Private build needs p4/main/local.h. See docs/P4.md")
    endif()
    target_compile_definitions(${COMPONENT_LIB} PRIVATE SKYDAR_CONNECT=1)
endif()
