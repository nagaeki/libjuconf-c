cmake_minimum_required(VERSION 3.16)

project(juconf_component_closure_consumers LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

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
    target_link_libraries(
        "juconf_${name}_closure_consumer"
        PRIVATE json-c::json-c
    )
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

set(
    JUCONF_CLOSURE_DEFINITIONS
    JUCONF_RESULT_IMPLEMENTATION
    JUCONF_SCHEMA_IMPLEMENTATION
    JUCONF_TREE_IMPLEMENTATION
    JUCONF_VALIDATE_IMPLEMENTATION
    JUCONF_JUNOS_IMPLEMENTATION
    JUCONF_JUNOS_EXTENDED_IMPLEMENTATION
)
juconf_add_closure_consumer(junos-extended test_junos_extended.c)
