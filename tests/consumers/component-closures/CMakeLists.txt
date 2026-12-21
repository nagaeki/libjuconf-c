cmake_minimum_required(VERSION 3.16)

project(juconf_component_closure_consumers LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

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

function(juconf_add_closure_consumer name)
    add_executable(
        "juconf_${name}_closure_consumer"
        "${JUCONF_TEST_SOURCE_DIR}/${ARGN}"
    )
    target_include_directories(
        "juconf_${name}_closure_consumer"
        PRIVATE
            "${JUCONF_CLOSURE_INCLUDE_ROOT}/${name}/include"
    )
    # The caller passes implementation macros as target definitions.
    target_compile_definitions(
        "juconf_${name}_closure_consumer"
        PRIVATE ${JUCONF_CLOSURE_DEFINITIONS}
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            "juconf_${name}_closure_consumer"
            PRIVATE json-c::json-c
        )
    else()
        target_include_directories(
            "juconf_${name}_closure_consumer"
            PRIVATE "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            "juconf_${name}_closure_consumer"
            PRIVATE "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(
            "juconf_${name}_closure_consumer"
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Werror
        )
    endif()
    add_test(
        NAME "juconf_${name}_closure_consumer"
        COMMAND "juconf_${name}_closure_consumer"
    )
endfunction()

set(
    JUCONF_CLOSURE_DEFINITIONS
    JUCONF_RESULT_IMPLEMENTATION
    JUCONF_SCHEMA_IMPLEMENTATION
    JUCONF_TREE_IMPLEMENTATION
)
juconf_add_closure_consumer(structural test_schema_tree.c)

set(
    JUCONF_CLOSURE_DEFINITIONS
    JUCONF_RESULT_IMPLEMENTATION
    JUCONF_SCHEMA_IMPLEMENTATION
    JUCONF_TREE_IMPLEMENTATION
    JUCONF_VALIDATE_IMPLEMENTATION
)
juconf_add_closure_consumer(validate test_validate_tree.c)

set(
    JUCONF_CLOSURE_DEFINITIONS
    JUCONF_RESULT_IMPLEMENTATION
    JUCONF_SCHEMA_IMPLEMENTATION
    JUCONF_TREE_IMPLEMENTATION
    JUCONF_EDIT_IMPLEMENTATION
)
juconf_add_closure_consumer(edit test_edit_tree.c)

set(
    JUCONF_CLOSURE_DEFINITIONS
    JUCONF_RESULT_IMPLEMENTATION
    JUCONF_SCHEMA_IMPLEMENTATION
    JUCONF_TREE_IMPLEMENTATION
    JUCONF_VALIDATE_IMPLEMENTATION
    JUCONF_JUNOS_IMPLEMENTATION
)
juconf_add_closure_consumer(junos test_junos.c)
