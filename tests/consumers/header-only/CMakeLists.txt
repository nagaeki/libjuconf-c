cmake_minimum_required(VERSION 3.16)

project(juconf_header_only_consumer LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(json-c CONFIG QUIET)
if(NOT TARGET json-c::json-c)
    find_path(JUCONF_JSON_C_INCLUDE_DIR json-c/json.h)
    find_library(JUCONF_JSON_C_LIBRARY NAMES json-c)
    if(NOT JUCONF_JSON_C_INCLUDE_DIR OR NOT JUCONF_JSON_C_LIBRARY)
        message(FATAL_ERROR "json-c headers and library are required")
    endif()
    add_library(json-c::json-c UNKNOWN IMPORTED)
    set_target_properties(
        json-c::json-c
        PROPERTIES
            IMPORTED_LOCATION "${JUCONF_JSON_C_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${JUCONF_JSON_C_INCLUDE_DIR}"
    )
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
target_link_libraries(
    juconf_header_only_consumer
    PRIVATE json-c::json-c
)

enable_testing()
add_test(
    NAME juconf_header_only_consumer
    COMMAND juconf_header_only_consumer
)
