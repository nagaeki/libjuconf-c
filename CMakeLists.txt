cmake_minimum_required(VERSION 3.16)

project(libjuconf-c VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(
    JUCONF_BUILD_SHARED
    "Build the shared libjuconf library"
    ON
)
option(
    JUCONF_BUILD_STATIC
    "Build the optional static libjuconf archive"
    OFF
)
if(NOT JUCONF_BUILD_SHARED AND NOT JUCONF_BUILD_STATIC)
    message(
        FATAL_ERROR
        "At least one of JUCONF_BUILD_SHARED or "
        "JUCONF_BUILD_STATIC must be enabled"
    )
endif()

set(JUCONF_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/juconf-c")
set(JUCONF_INSTALL_PKGCONFIGDIR "${CMAKE_INSTALL_LIBDIR}/pkgconfig")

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

function(juconf_link_json_c target)
    target_link_libraries(${target} PRIVATE json-c::json-c)
endfunction()

add_library(juconf_objects OBJECT src/juconf_impl.c)
target_include_directories(
    juconf_objects
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
juconf_link_json_c(juconf_objects)
set_target_properties(
    juconf_objects
    PROPERTIES
        C_VISIBILITY_PRESET hidden
        POSITION_INDEPENDENT_CODE ON
)
juconf_enable_warnings(juconf_objects)

if(JUCONF_BUILD_SHARED)
    add_library(juconf SHARED $<TARGET_OBJECTS:juconf_objects>)
    add_library(juconf::juconf ALIAS juconf)
    target_include_directories(
        juconf
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    juconf_link_json_c(juconf)
    set_target_properties(
        juconf
        PROPERTIES
            C_VISIBILITY_PRESET hidden
            OUTPUT_NAME juconf
            SOVERSION 1
            VERSION "${PROJECT_VERSION}"
    )

    install(
        TARGETS juconf
        EXPORT juconf-c-targets
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    )
endif()
install(
    DIRECTORY include/juconf
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
configure_file(
    pkgconfig/libjuconf-c.pc.in
    "${CMAKE_CURRENT_BINARY_DIR}/libjuconf-c.pc"
    @ONLY
)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/libjuconf-c.pc"
    DESTINATION "${JUCONF_INSTALL_PKGCONFIGDIR}"
)

configure_package_config_file(
    cmake/juconf-c-config.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/juconf-c-config.cmake"
    INSTALL_DESTINATION "${JUCONF_INSTALL_CMAKEDIR}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/juconf-c-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/juconf-c-config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/juconf-c-config-version.cmake"
    DESTINATION "${JUCONF_INSTALL_CMAKEDIR}"
)
install(
    EXPORT juconf-c-targets
    FILE juconf-c-targets.cmake
    NAMESPACE juconf::
    DESTINATION "${JUCONF_INSTALL_CMAKEDIR}"
)

if(JUCONF_BUILD_STATIC)
    add_library(juconf_static STATIC $<TARGET_OBJECTS:juconf_objects>)
    add_library(juconf::juconf_static ALIAS juconf_static)
    target_include_directories(
        juconf_static
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    juconf_link_json_c(juconf_static)
    set_target_properties(
        juconf_static
        PROPERTIES
            OUTPUT_NAME juconf
    )
    install(
        TARGETS juconf_static
        EXPORT juconf-c-targets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    )
endif()

include(CTest)
if(BUILD_TESTING)
    if(JUCONF_BUILD_SHARED)
        set(JUCONF_TEST_TARGET juconf::juconf)
    else()
        set(JUCONF_TEST_TARGET juconf::juconf_static)
    endif()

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
            "juconf_declaration_${JUCONF_DECLARATION_HEADER}_compile"
            OBJECT
            "tests/${JUCONF_DECLARATION_SOURCE_HEADER}_declaration_compile.c"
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
    target_link_libraries(juconf_tests PRIVATE ${JUCONF_TEST_TARGET})
    juconf_enable_warnings(juconf_tests)
    add_test(NAME juconf_tests COMMAND juconf_tests)

    add_executable(juconf_edit_tests tests/test_edit_tree.c)
    target_link_libraries(juconf_edit_tests PRIVATE ${JUCONF_TEST_TARGET})
    juconf_enable_warnings(juconf_edit_tests)
    add_test(NAME juconf_edit_tests COMMAND juconf_edit_tests)

    add_executable(juconf_validate_tests tests/test_validate_tree.c)
    target_link_libraries(
        juconf_validate_tests
        PRIVATE ${JUCONF_TEST_TARGET}
    )
    juconf_enable_warnings(juconf_validate_tests)
    add_test(NAME juconf_validate_tests COMMAND juconf_validate_tests)

    add_executable(juconf_junos_tests tests/test_junos.c)
    target_link_libraries(juconf_junos_tests PRIVATE ${JUCONF_TEST_TARGET})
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
    juconf_link_json_c(juconf_junos_selected_header_only_tests)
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
    juconf_link_json_c(juconf_junos_selected_translation_unit_tests)
    juconf_enable_warnings(
        juconf_junos_selected_translation_unit_tests
    )
    add_test(
        NAME juconf_junos_selected_translation_unit_tests
        COMMAND juconf_junos_selected_translation_unit_tests
    )

    add_executable(
        juconf_junos_extended_tests
        tests/test_junos_extended.c
    )
    target_link_libraries(
        juconf_junos_extended_tests
        PRIVATE ${JUCONF_TEST_TARGET}
    )
    juconf_enable_warnings(juconf_junos_extended_tests)
    add_test(
        NAME juconf_junos_extended_tests
        COMMAND juconf_junos_extended_tests
    )

    add_executable(
        juconf_junos_extended_selected_header_only_tests
        tests/test_junos_extended.c
    )
    target_include_directories(
        juconf_junos_extended_selected_header_only_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        juconf_junos_extended_selected_header_only_tests
        PRIVATE
            JUCONF_RESULT_IMPLEMENTATION
            JUCONF_SCHEMA_IMPLEMENTATION
            JUCONF_TREE_IMPLEMENTATION
            JUCONF_VALIDATE_IMPLEMENTATION
            JUCONF_JUNOS_IMPLEMENTATION
            JUCONF_JUNOS_EXTENDED_IMPLEMENTATION
    )
    juconf_link_json_c(juconf_junos_extended_selected_header_only_tests)
    juconf_enable_warnings(
        juconf_junos_extended_selected_header_only_tests
    )
    add_test(
        NAME juconf_junos_extended_selected_header_only_tests
        COMMAND juconf_junos_extended_selected_header_only_tests
    )

    add_executable(
        juconf_junos_extended_selected_translation_unit_tests
        tests/test_junos_extended.c
        tests/tree_translation_unit.c
        tests/validate_translation_unit.c
        tests/junos_translation_unit.c
        tests/junos_extended_translation_unit.c
    )
    target_include_directories(
        juconf_junos_extended_selected_translation_unit_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    juconf_link_json_c(
        juconf_junos_extended_selected_translation_unit_tests
    )
    juconf_enable_warnings(
        juconf_junos_extended_selected_translation_unit_tests
    )
    add_test(
        NAME juconf_junos_extended_selected_translation_unit_tests
        COMMAND juconf_junos_extended_selected_translation_unit_tests
    )

    add_executable(
        juconf_schema_composition_tests
        tests/test_schema_composition.c
    )
    target_link_libraries(
        juconf_schema_composition_tests
        PRIVATE
            ${JUCONF_TEST_TARGET}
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
    juconf_link_json_c(
        juconf_schema_composition_selected_header_only_tests
    )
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
    juconf_link_json_c(
        juconf_schema_composition_selected_translation_unit_tests
    )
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
    juconf_link_json_c(juconf_validate_selected_header_only_tests)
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
    juconf_link_json_c(juconf_header_only_tests)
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
    juconf_link_json_c(juconf_selected_header_only_tests)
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
    juconf_link_json_c(juconf_edit_selected_header_only_tests)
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
    juconf_link_json_c(juconf_selected_separate_translation_unit_tests)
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
    juconf_link_json_c(juconf_validate_selected_translation_unit_tests)
    juconf_enable_warnings(
        juconf_validate_selected_translation_unit_tests
    )
    add_test(
        NAME juconf_validate_selected_translation_unit_tests
        COMMAND juconf_validate_selected_translation_unit_tests
    )

    if(NOT CMAKE_CROSSCOMPILING)
        find_package(PkgConfig QUIET)
        if(CMAKE_CONFIGURATION_TYPES)
            set(JUCONF_CONSUMER_TEST_CONFIG "$<CONFIG>")
        else()
            set(JUCONF_CONSUMER_TEST_CONFIG "")
        endif()
        add_test(
            NAME juconf_consumer_modes
            COMMAND
                "${CMAKE_COMMAND}"
                "-DTEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/consumer-modes"
                "-DTEST_CMAKE_COMMAND=${CMAKE_COMMAND}"
                "-DTEST_CTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
                "-DTEST_C_COMPILER=${CMAKE_C_COMPILER}"
                "-DTEST_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}"
                "-DTEST_PKG_CONFIG=${PKG_CONFIG_EXECUTABLE}"
                "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
                "-DTEST_GENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}"
                "-DTEST_GENERATOR_TOOLSET=${CMAKE_GENERATOR_TOOLSET}"
                "-DTEST_CONFIG=${JUCONF_CONSUMER_TEST_CONFIG}"
                -P
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_consumer_modes.cmake"
        )
    endif()
endif()
