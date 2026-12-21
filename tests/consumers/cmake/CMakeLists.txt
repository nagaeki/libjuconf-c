cmake_minimum_required(VERSION 3.16)

project(juconf_cmake_consumer LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

find_package(juconf-c 0.1 CONFIG REQUIRED)

if(JUCONF_EXPECT_SHARED AND NOT TARGET juconf::juconf)
    message(FATAL_ERROR "juconf::juconf was not exported")
endif()
if(JUCONF_EXPECT_NO_SHARED AND TARGET juconf::juconf)
    message(FATAL_ERROR "juconf::juconf should not have been exported")
endif()
if(JUCONF_EXPECT_STATIC AND NOT TARGET juconf::juconf_static)
    message(FATAL_ERROR "juconf::juconf_static was not exported")
endif()

if(TARGET juconf::juconf)
    add_executable(
        juconf_shared_consumer
        "${CMAKE_CURRENT_LIST_DIR}/../consumer.c"
    )
    target_link_libraries(juconf_shared_consumer PRIVATE juconf::juconf)
    if(JUCONF_RUNTIME_LIBRARY_DIR)
        set_target_properties(
            juconf_shared_consumer
            PROPERTIES BUILD_RPATH "${JUCONF_RUNTIME_LIBRARY_DIR}"
        )
    endif()
    add_test(
        NAME juconf_shared_consumer
        COMMAND juconf_shared_consumer
    )
endif()

if(TARGET juconf::juconf_static)
    add_executable(
        juconf_static_consumer
        "${CMAKE_CURRENT_LIST_DIR}/../consumer.c"
    )
    target_link_libraries(
        juconf_static_consumer
        PRIVATE juconf::juconf_static
    )
    add_test(
        NAME juconf_static_consumer
        COMMAND juconf_static_consumer
    )
endif()
