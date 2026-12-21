cmake_minimum_required(VERSION 3.16)

project(libjuconf-c VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(json-c CONFIG QUIET)
if(TARGET json-c::json-c)
    set(JUCONF_JSON_C_TARGET json-c::json-c)
else()
    find_path(JUCONF_JSON_C_INCLUDE_DIR json-c/json.h REQUIRED)
    find_library(JUCONF_JSON_C_LIBRARY NAMES json-c REQUIRED)
    set(JUCONF_JSON_C_TARGET "${JUCONF_JSON_C_LIBRARY}")
endif()

function(juconf_enable_warnings target)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(
            ${target}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Werror
        )
    endif()
endfunction()

add_library(juconf_objects OBJECT src/juconf_impl.c)
target_include_directories(
    juconf_objects
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
if(TARGET json-c::json-c)
    target_link_libraries(juconf_objects PRIVATE json-c::json-c)
else()
    target_include_directories(
        juconf_objects
        PRIVATE
            "${JUCONF_JSON_C_INCLUDE_DIR}"
    )
    target_link_libraries(
        juconf_objects
        PRIVATE
            "${JUCONF_JSON_C_LIBRARY}"
    )
endif()
set_target_properties(
    juconf_objects
    PROPERTIES
        C_VISIBILITY_PRESET hidden
        POSITION_INDEPENDENT_CODE ON
)
juconf_enable_warnings(juconf_objects)

add_library(juconf SHARED $<TARGET_OBJECTS:juconf_objects>)
add_library(juconf::juconf ALIAS juconf)
target_include_directories(
    juconf
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
if(TARGET json-c::json-c)
    target_link_libraries(juconf PRIVATE json-c::json-c)
else()
    target_link_libraries(juconf PRIVATE "${JUCONF_JSON_C_LIBRARY}")
endif()
set_target_properties(
    juconf
    PROPERTIES
        C_VISIBILITY_PRESET hidden
        OUTPUT_NAME juconf
        SOVERSION 1
        VERSION "${PROJECT_VERSION}"
)

option(JUCONF_BUILD_STATIC "Build the optional static libjuconf archive" OFF)
if(JUCONF_BUILD_STATIC)
    add_library(juconf_static STATIC $<TARGET_OBJECTS:juconf_objects>)
    add_library(juconf::juconf_static ALIAS juconf_static)
    target_include_directories(
        juconf_static
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    if(TARGET json-c::json-c)
        target_link_libraries(juconf_static PRIVATE json-c::json-c)
    else()
        target_link_libraries(
            juconf_static
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    set_target_properties(
        juconf_static
        PROPERTIES
            OUTPUT_NAME juconf
    )
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(
        JUCONF_DECLARATION_HEADER
        result
        schema
        tree
        validate
        edit
        junos
        juconf
    )
        add_library(
            "juconf_declaration_${JUCONF_DECLARATION_HEADER}_compile"
            OBJECT
            "tests/${JUCONF_DECLARATION_HEADER}_declaration_compile.c"
        )
        target_include_directories(
            "juconf_declaration_${JUCONF_DECLARATION_HEADER}_compile"
            PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/include"
        )
        juconf_enable_warnings(
            "juconf_declaration_${JUCONF_DECLARATION_HEADER}_compile"
        )
    endforeach()

    add_executable(juconf_tests tests/test_schema_tree.c)
    target_link_libraries(juconf_tests PRIVATE juconf::juconf)
    juconf_enable_warnings(juconf_tests)
    add_test(NAME juconf_tests COMMAND juconf_tests)

    add_executable(juconf_edit_tests tests/test_edit_tree.c)
    target_link_libraries(juconf_edit_tests PRIVATE juconf::juconf)
    juconf_enable_warnings(juconf_edit_tests)
    add_test(NAME juconf_edit_tests COMMAND juconf_edit_tests)

    add_executable(juconf_validate_tests tests/test_validate_tree.c)
    target_link_libraries(juconf_validate_tests PRIVATE juconf::juconf)
    juconf_enable_warnings(juconf_validate_tests)
    add_test(NAME juconf_validate_tests COMMAND juconf_validate_tests)

    add_executable(juconf_junos_tests tests/test_junos.c)
    target_link_libraries(juconf_junos_tests PRIVATE juconf::juconf)
    juconf_enable_warnings(juconf_junos_tests)
    add_test(NAME juconf_junos_tests COMMAND juconf_junos_tests)

    add_executable(
        juconf_junos_selected_header_only_tests
        tests/test_junos.c
    )
    target_include_directories(
        juconf_junos_selected_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_junos_selected_header_only_tests
        PRIVATE
            JUCONF_RESULT_IMPLEMENTATION
            JUCONF_SCHEMA_IMPLEMENTATION
            JUCONF_TREE_IMPLEMENTATION
            JUCONF_VALIDATE_IMPLEMENTATION
            JUCONF_JUNOS_IMPLEMENTATION
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_junos_selected_header_only_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_junos_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_junos_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(juconf_junos_selected_header_only_tests)
    add_test(
        NAME juconf_junos_selected_header_only_tests
        COMMAND juconf_junos_selected_header_only_tests
    )

    add_executable(
        juconf_junos_selected_translation_unit_tests
        tests/test_junos.c
        tests/tree_translation_unit.c
        tests/validate_translation_unit.c
        tests/junos_translation_unit.c
    )
    target_include_directories(
        juconf_junos_selected_translation_unit_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_junos_selected_translation_unit_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_junos_selected_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_junos_selected_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(
        juconf_junos_selected_translation_unit_tests
    )
    add_test(
        NAME juconf_junos_selected_translation_unit_tests
        COMMAND juconf_junos_selected_translation_unit_tests
    )

    add_executable(
        juconf_schema_composition_tests
        tests/test_schema_composition.c
    )
    target_link_libraries(
        juconf_schema_composition_tests
        PRIVATE
            juconf::juconf
    )
    juconf_enable_warnings(juconf_schema_composition_tests)
    add_test(
        NAME juconf_schema_composition_tests
        COMMAND juconf_schema_composition_tests
    )

    add_executable(
        juconf_schema_composition_selected_header_only_tests
        tests/test_schema_composition.c
    )
    target_include_directories(
        juconf_schema_composition_selected_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_schema_composition_selected_header_only_tests
        PRIVATE
            JUCONF_RESULT_IMPLEMENTATION
            JUCONF_SCHEMA_IMPLEMENTATION
            JUCONF_TREE_IMPLEMENTATION
            JUCONF_VALIDATE_IMPLEMENTATION
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_schema_composition_selected_header_only_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_schema_composition_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_schema_composition_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(
        juconf_schema_composition_selected_header_only_tests
    )
    add_test(
        NAME juconf_schema_composition_selected_header_only_tests
        COMMAND juconf_schema_composition_selected_header_only_tests
    )

    add_executable(
        juconf_schema_composition_selected_translation_unit_tests
        tests/test_schema_composition.c
        tests/tree_translation_unit.c
        tests/validate_translation_unit.c
    )
    target_include_directories(
        juconf_schema_composition_selected_translation_unit_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_schema_composition_selected_translation_unit_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_schema_composition_selected_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_schema_composition_selected_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(
        juconf_schema_composition_selected_translation_unit_tests
    )
    add_test(
        NAME juconf_schema_composition_selected_translation_unit_tests
        COMMAND juconf_schema_composition_selected_translation_unit_tests
    )

    add_executable(
        juconf_validate_selected_header_only_tests
        tests/test_validate_tree.c
    )
    target_include_directories(
        juconf_validate_selected_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_validate_selected_header_only_tests
        PRIVATE
            JUCONF_RESULT_IMPLEMENTATION
            JUCONF_SCHEMA_IMPLEMENTATION
            JUCONF_TREE_IMPLEMENTATION
            JUCONF_VALIDATE_IMPLEMENTATION
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_validate_selected_header_only_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_validate_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_validate_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(juconf_validate_selected_header_only_tests)
    add_test(
        NAME juconf_validate_selected_header_only_tests
        COMMAND juconf_validate_selected_header_only_tests
    )

    add_executable(
        juconf_header_only_tests
        tests/test_schema_tree.c
    )
    target_include_directories(
        juconf_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_header_only_tests
        PRIVATE
            JUCONF_IMPLEMENTATION
    )
    if(TARGET json-c::json-c)
        target_link_libraries(juconf_header_only_tests PRIVATE json-c::json-c)
    else()
        target_include_directories(
            juconf_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(juconf_header_only_tests)
    add_test(
        NAME juconf_header_only_tests
        COMMAND juconf_header_only_tests
    )

    add_executable(
        juconf_selected_header_only_tests
        tests/test_schema_tree.c
    )
    target_include_directories(
        juconf_selected_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_selected_header_only_tests
        PRIVATE
            JUCONF_RESULT_IMPLEMENTATION
            JUCONF_SCHEMA_IMPLEMENTATION
            JUCONF_TREE_IMPLEMENTATION
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_selected_header_only_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(juconf_selected_header_only_tests)
    add_test(
        NAME juconf_selected_header_only_tests
        COMMAND juconf_selected_header_only_tests
    )

    add_executable(
        juconf_edit_selected_header_only_tests
        tests/test_edit_tree.c
    )
    target_include_directories(
        juconf_edit_selected_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_edit_selected_header_only_tests
        PRIVATE
            JUCONF_RESULT_IMPLEMENTATION
            JUCONF_SCHEMA_IMPLEMENTATION
            JUCONF_TREE_IMPLEMENTATION
            JUCONF_EDIT_IMPLEMENTATION
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_edit_selected_header_only_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_edit_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_edit_selected_header_only_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(juconf_edit_selected_header_only_tests)
    add_test(
        NAME juconf_edit_selected_header_only_tests
        COMMAND juconf_edit_selected_header_only_tests
    )

    add_executable(
        juconf_selected_separate_translation_unit_tests
        tests/test_edit_tree.c
        tests/tree_translation_unit.c
        tests/edit_translation_unit.c
    )
    target_include_directories(
        juconf_selected_separate_translation_unit_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_selected_separate_translation_unit_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_selected_separate_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_selected_separate_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(
        juconf_selected_separate_translation_unit_tests
    )
    add_test(
        NAME juconf_selected_separate_translation_unit_tests
        COMMAND juconf_selected_separate_translation_unit_tests
    )

    add_executable(
        juconf_validate_selected_translation_unit_tests
        tests/test_validate_tree.c
        tests/tree_translation_unit.c
        tests/validate_translation_unit.c
    )
    target_include_directories(
        juconf_validate_selected_translation_unit_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    if(TARGET json-c::json-c)
        target_link_libraries(
            juconf_validate_selected_translation_unit_tests
            PRIVATE
                json-c::json-c
        )
    else()
        target_include_directories(
            juconf_validate_selected_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_INCLUDE_DIR}"
        )
        target_link_libraries(
            juconf_validate_selected_translation_unit_tests
            PRIVATE
                "${JUCONF_JSON_C_LIBRARY}"
        )
    endif()
    juconf_enable_warnings(
        juconf_validate_selected_translation_unit_tests
    )
    add_test(
        NAME juconf_validate_selected_translation_unit_tests
        COMMAND juconf_validate_selected_translation_unit_tests
    )
endif()
