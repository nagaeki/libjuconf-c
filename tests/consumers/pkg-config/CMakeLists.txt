cmake_minimum_required(VERSION 3.16)

project(juconf_pkg_config_consumer LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)

set(JUCONF_PKGCONFIG_QUERY --cflags)
if(JUCONF_PKGCONFIG_STATIC)
    list(APPEND JUCONF_PKGCONFIG_QUERY --static)
endif()
execute_process(
    COMMAND
        "${PKG_CONFIG_EXECUTABLE}"
        ${JUCONF_PKGCONFIG_QUERY}
        libjuconf-c
    RESULT_VARIABLE cflags_status
    OUTPUT_VARIABLE juconf_cflags
    ERROR_VARIABLE cflags_error
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT cflags_status EQUAL 0)
    message(FATAL_ERROR "pkg-config --cflags failed: ${cflags_error}")
endif()

set(JUCONF_PKGCONFIG_QUERY --libs)
if(JUCONF_PKGCONFIG_STATIC)
    list(APPEND JUCONF_PKGCONFIG_QUERY --static)
endif()
execute_process(
    COMMAND
        "${PKG_CONFIG_EXECUTABLE}"
        ${JUCONF_PKGCONFIG_QUERY}
        libjuconf-c
    RESULT_VARIABLE libs_status
    OUTPUT_VARIABLE juconf_libs
    ERROR_VARIABLE libs_error
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT libs_status EQUAL 0)
    message(FATAL_ERROR "pkg-config --libs failed: ${libs_error}")
endif()

separate_arguments(juconf_cflags UNIX_COMMAND "${juconf_cflags}")
separate_arguments(juconf_libs UNIX_COMMAND "${juconf_libs}")

set(consumer_name juconf_pkg_config_shared_consumer)
if(JUCONF_PKGCONFIG_STATIC)
    set(consumer_name juconf_pkg_config_static_consumer)
endif()

add_executable(
    ${consumer_name}
    "${CMAKE_CURRENT_LIST_DIR}/../consumer.c"
)
target_compile_options(${consumer_name} PRIVATE ${juconf_cflags})
target_link_options(${consumer_name} PRIVATE ${juconf_libs})
if(NOT JUCONF_PKGCONFIG_STATIC AND JUCONF_RUNTIME_LIBRARY_DIR)
    set_target_properties(
        ${consumer_name}
        PROPERTIES BUILD_RPATH "${JUCONF_RUNTIME_LIBRARY_DIR}"
    )
endif()

enable_testing()
add_test(NAME ${consumer_name} COMMAND ${consumer_name})
