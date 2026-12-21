cmake_minimum_required(VERSION 3.16)

foreach(
    REQUIRED_VARIABLE
    TEST_SOURCE_DIR
    TEST_WORK_DIR
    TEST_CMAKE_COMMAND
    TEST_CTEST_COMMAND
    TEST_C_COMPILER
    TEST_INSTALL_LIBDIR
)
    if(NOT ${REQUIRED_VARIABLE})
        message(FATAL_ERROR "${REQUIRED_VARIABLE} is required")
    endif()
endforeach()

function(run_checked label)
    execute_process(
        COMMAND ${ARGN}
        RESULT_VARIABLE exit_code
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
    )
    if(NOT exit_code EQUAL 0)
        message(
            FATAL_ERROR
            "${label} failed with exit code ${exit_code}\n"
            "${output}\n${error}"
        )
    endif()
endfunction()

file(REMOVE_RECURSE "${TEST_WORK_DIR}")
set(library_build_dir "${TEST_WORK_DIR}/library-build")
set(install_dir "${TEST_WORK_DIR}/install")
set(install_libdir "${install_dir}/${TEST_INSTALL_LIBDIR}")

set(generator_args)
if(TEST_GENERATOR)
    list(APPEND generator_args -G "${TEST_GENERATOR}")
endif()
if(TEST_GENERATOR_PLATFORM)
    list(APPEND generator_args -A "${TEST_GENERATOR_PLATFORM}")
endif()
if(TEST_GENERATOR_TOOLSET)
    list(APPEND generator_args -T "${TEST_GENERATOR_TOOLSET}")
endif()

set(config_args)
if(TEST_CONFIG)
    list(APPEND config_args --config "${TEST_CONFIG}")
endif()

run_checked(
    "configure library"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}"
    -B "${library_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DCMAKE_INSTALL_PREFIX=${install_dir}"
    -DBUILD_TESTING=OFF
    -DJUCONF_BUILD_SHARED=ON
    -DJUCONF_BUILD_STATIC=ON
)
run_checked(
    "build library"
    "${TEST_CMAKE_COMMAND}"
    --build "${library_build_dir}"
    ${config_args}
)
run_checked(
    "install library"
    "${TEST_CMAKE_COMMAND}"
    --install "${library_build_dir}"
    ${config_args}
)

set(consumer_build_dir "${TEST_WORK_DIR}/cmake-consumer-build")
run_checked(
    "configure CMake package consumer"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}/tests/consumers/cmake"
    -B "${consumer_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DCMAKE_PREFIX_PATH=${install_dir}"
    "-DJUCONF_RUNTIME_LIBRARY_DIR=${install_libdir}"
    -DJUCONF_EXPECT_SHARED=ON
    -DJUCONF_EXPECT_STATIC=ON
)
run_checked(
    "build CMake package consumer"
    "${TEST_CMAKE_COMMAND}"
    --build "${consumer_build_dir}"
    ${config_args}
)

set(ctest_config_args)
if(TEST_CONFIG)
    list(APPEND ctest_config_args -C "${TEST_CONFIG}")
endif()
run_checked(
    "run CMake package consumer"
    "${TEST_CMAKE_COMMAND}"
    -E env
    "DYLD_LIBRARY_PATH=${install_libdir}"
    "LD_LIBRARY_PATH=${install_libdir}"
    "${TEST_CMAKE_COMMAND}"
    -E chdir "${consumer_build_dir}"
    "${TEST_CTEST_COMMAND}"
    --output-on-failure
    ${ctest_config_args}
)

set(
    static_only_build_dir
    "${TEST_WORK_DIR}/static-only-library-build"
)
set(static_only_install_dir "${TEST_WORK_DIR}/static-only-install")
set(
    static_only_install_libdir
    "${static_only_install_dir}/${TEST_INSTALL_LIBDIR}"
)
run_checked(
    "configure static-only library"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}"
    -B "${static_only_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DCMAKE_INSTALL_PREFIX=${static_only_install_dir}"
    -DBUILD_TESTING=OFF
    -DJUCONF_BUILD_SHARED=OFF
    -DJUCONF_BUILD_STATIC=ON
)
run_checked(
    "build static-only library"
    "${TEST_CMAKE_COMMAND}"
    --build "${static_only_build_dir}"
    ${config_args}
)
run_checked(
    "install static-only library"
    "${TEST_CMAKE_COMMAND}"
    --install "${static_only_build_dir}"
    ${config_args}
)
set(
    static_only_consumer_build_dir
    "${TEST_WORK_DIR}/static-only-consumer-build"
)
run_checked(
    "configure static-only CMake package consumer"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}/tests/consumers/cmake"
    -B "${static_only_consumer_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DCMAKE_PREFIX_PATH=${static_only_install_dir}"
    "-DJUCONF_RUNTIME_LIBRARY_DIR=${static_only_install_libdir}"
    -DJUCONF_EXPECT_SHARED=OFF
    -DJUCONF_EXPECT_NO_SHARED=ON
    -DJUCONF_EXPECT_STATIC=ON
)
run_checked(
    "build static-only CMake package consumer"
    "${TEST_CMAKE_COMMAND}"
    --build "${static_only_consumer_build_dir}"
    ${config_args}
)
run_checked(
    "run static-only CMake package consumer"
    "${TEST_CMAKE_COMMAND}"
    -E chdir "${static_only_consumer_build_dir}"
    "${TEST_CTEST_COMMAND}"
    --output-on-failure
    ${ctest_config_args}
)

set(header_only_build_dir "${TEST_WORK_DIR}/header-only-consumer-build")
run_checked(
    "configure header-only consumer"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}/tests/consumers/header-only"
    -B "${header_only_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DJUCONF_INCLUDE_DIR=${install_dir}/include"
)
run_checked(
    "build header-only consumer"
    "${TEST_CMAKE_COMMAND}"
    --build "${header_only_build_dir}"
    ${config_args}
)
run_checked(
    "run header-only consumer"
    "${TEST_CMAKE_COMMAND}"
    -E chdir "${header_only_build_dir}"
    "${TEST_CTEST_COMMAND}"
    --output-on-failure
    ${ctest_config_args}
)

set(
    declaration_build_dir
    "${TEST_WORK_DIR}/declaration-consumers-build"
)
run_checked(
    "configure installed declaration consumers"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}/tests/consumers/declarations"
    -B "${declaration_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DJUCONF_INCLUDE_DIR=${install_dir}/include"
    "-DJUCONF_DECLARATION_SOURCE_DIR=${TEST_SOURCE_DIR}/tests"
)
run_checked(
    "build installed declaration consumers"
    "${TEST_CMAKE_COMMAND}"
    --build "${declaration_build_dir}"
    ${config_args}
)

set(closure_include_root "${TEST_WORK_DIR}/closure-includes")
function(stage_closure_headers closure)
    set(closure_header_dir "${closure_include_root}/${closure}/include/juconf")
    file(MAKE_DIRECTORY "${closure_header_dir}")
    foreach(header IN LISTS ARGN)
        file(
            COPY
            "${TEST_SOURCE_DIR}/include/juconf/${header}.h"
            DESTINATION "${closure_header_dir}"
        )
    endforeach()
    if("junos" IN_LIST ARGN OR "junos-extended" IN_LIST ARGN)
        file(
            COPY
            "${TEST_SOURCE_DIR}/include/juconf/junos"
            DESTINATION "${closure_header_dir}"
        )
    endif()
    if("junos-extended" IN_LIST ARGN)
        file(
            COPY
            "${TEST_SOURCE_DIR}/include/juconf/junos-extended"
            DESTINATION "${closure_header_dir}"
        )
    endif()
endfunction()
stage_closure_headers(structural result schema tree)
stage_closure_headers(validate result schema tree validate)
stage_closure_headers(edit result schema tree edit)
stage_closure_headers(junos result schema tree validate junos)
stage_closure_headers(
    junos-extended
    result
    schema
    tree
    validate
    junos
    junos-extended
)

set(closure_build_dir "${TEST_WORK_DIR}/closure-consumers-build")
run_checked(
    "configure component closure consumers"
    "${TEST_CMAKE_COMMAND}"
    -S "${TEST_SOURCE_DIR}/tests/consumers/component-closures"
    -B "${closure_build_dir}"
    ${generator_args}
    "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
    "-DJUCONF_TEST_SOURCE_DIR=${TEST_SOURCE_DIR}/tests"
    "-DJUCONF_CLOSURE_INCLUDE_ROOT=${closure_include_root}"
)
run_checked(
    "build component closure consumers"
    "${TEST_CMAKE_COMMAND}"
    --build "${closure_build_dir}"
    ${config_args}
)
run_checked(
    "run component closure consumers"
    "${TEST_CMAKE_COMMAND}"
    -E chdir "${closure_build_dir}"
    "${TEST_CTEST_COMMAND}"
    --output-on-failure
    ${ctest_config_args}
)

set(
    pkg_config_metadata
    "${install_libdir}/pkgconfig/libjuconf-c.pc"
)
if(NOT EXISTS "${pkg_config_metadata}")
    message(FATAL_ERROR "missing pkg-config metadata: ${pkg_config_metadata}")
endif()
set(
    static_pkg_config_metadata
    "${static_only_install_libdir}/pkgconfig/libjuconf-c.pc"
)
if(NOT EXISTS "${static_pkg_config_metadata}")
    message(
        FATAL_ERROR
        "missing static pkg-config metadata: "
        "${static_pkg_config_metadata}"
    )
endif()

if(TEST_PKG_CONFIG)
    foreach(
        JUCONF_PKGCONFIG_MODE
        shared
        static
    )
        set(
            pkg_config_build_dir
            "${TEST_WORK_DIR}/pkg-config-${JUCONF_PKGCONFIG_MODE}-build"
        )
        set(pkg_config_static OFF)
        if(JUCONF_PKGCONFIG_MODE STREQUAL "static")
            set(pkg_config_static ON)
            set(pkg_config_install_libdir "${static_only_install_libdir}")
        else()
            set(pkg_config_install_libdir "${install_libdir}")
        endif()
        run_checked(
            "configure pkg-config ${JUCONF_PKGCONFIG_MODE} consumer"
            "${TEST_CMAKE_COMMAND}"
            -E env
            "PKG_CONFIG_PATH=${pkg_config_install_libdir}/pkgconfig"
            "${TEST_CMAKE_COMMAND}"
            -S "${TEST_SOURCE_DIR}/tests/consumers/pkg-config"
            -B "${pkg_config_build_dir}"
            ${generator_args}
            "-DCMAKE_C_COMPILER=${TEST_C_COMPILER}"
            "-DJUCONF_PKGCONFIG_STATIC=${pkg_config_static}"
            "-DJUCONF_RUNTIME_LIBRARY_DIR=${pkg_config_install_libdir}"
        )
        run_checked(
            "build pkg-config ${JUCONF_PKGCONFIG_MODE} consumer"
            "${TEST_CMAKE_COMMAND}"
            --build "${pkg_config_build_dir}"
            ${config_args}
        )
        run_checked(
            "run pkg-config ${JUCONF_PKGCONFIG_MODE} consumer"
            "${TEST_CMAKE_COMMAND}"
            -E env
            "DYLD_LIBRARY_PATH=${pkg_config_install_libdir}"
            "LD_LIBRARY_PATH=${pkg_config_install_libdir}"
            "PKG_CONFIG_PATH=${pkg_config_install_libdir}/pkgconfig"
            "${TEST_CMAKE_COMMAND}"
            -E chdir "${pkg_config_build_dir}"
            "${TEST_CTEST_COMMAND}"
            --output-on-failure
            ${ctest_config_args}
        )
    endforeach()
endif()
