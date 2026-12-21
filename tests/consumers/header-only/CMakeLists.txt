cmake_minimum_required(VERSION 3.16)

project(juconf_header_only_consumer LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(json-c CONFIG QUIET)
if(TARGET json-c::json-c)
    set(JUCONF_JSON_C_TARGET json-c::json-c)
else()
    find_path(JUCONF_JSON_C_INCLUDE_DIR json-c/json.h)
    find_library(JUCONF_JSON_C_LIBRARY NAMES json-c)
    if(NOT JUCONF_JSON_C_INCLUDE_DIR OR NOT JUCONF_JSON_C_LIBRARY)
        message(FATAL_ERROR "json-c headers and library are required")
    endif()
    set(JUCONF_JSON_C_TARGET "${JUCONF_JSON_C_LIBRARY}")
endif()

add_executable(
    juconf_header_only_consumer
    "${CMAKE_CURRENT_LIST_DIR}/../consumer.c"
)
target_compile_definitions(
    juconf_header_only_consumer
    PRIVATE JUCONF_CONSUMER_HEADER_ONLY
)
target_include_directories(
    juconf_header_only_consumer
    PRIVATE "${JUCONF_INCLUDE_DIR}"
)
if(TARGET json-c::json-c)
    target_link_libraries(
        juconf_header_only_consumer
        PRIVATE json-c::json-c
    )
else()
    target_include_directories(
        juconf_header_only_consumer
        PRIVATE "${JUCONF_JSON_C_INCLUDE_DIR}"
    )
    target_link_libraries(
        juconf_header_only_consumer
        PRIVATE "${JUCONF_JSON_C_LIBRARY}"
    )
endif()

enable_testing()
add_test(
    NAME juconf_header_only_consumer
    COMMAND juconf_header_only_consumer
)
