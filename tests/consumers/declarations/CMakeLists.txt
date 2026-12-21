cmake_minimum_required(VERSION 3.16)

project(juconf_declaration_consumers LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

foreach(
    JUCONF_DECLARATION_HEADER
    result
    schema
    tree
    validate
    edit
    junos
    junos-extended
    juconf
)
    string(
        REPLACE "-" "_"
        JUCONF_DECLARATION_SOURCE_HEADER
        "${JUCONF_DECLARATION_HEADER}"
    )
    add_library(
        "juconf_installed_declaration_${JUCONF_DECLARATION_HEADER}"
        OBJECT
        "${JUCONF_DECLARATION_SOURCE_DIR}/${JUCONF_DECLARATION_SOURCE_HEADER}_declaration_compile.c"
    )
    target_include_directories(
        "juconf_installed_declaration_${JUCONF_DECLARATION_HEADER}"
        PRIVATE "${JUCONF_INCLUDE_DIR}"
    )
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(
            "juconf_installed_declaration_${JUCONF_DECLARATION_HEADER}"
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Werror
        )
    endif()
endforeach()
