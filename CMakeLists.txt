cmake_minimum_required(VERSION 3.16)

project(gbcore
        VERSION 1.0.0
        DESCRIPTION "GB/T 46456 device-side protocol stack for constrained and cross-platform C99 targets"
        HOMEPAGE_URL "https://github.com/gb-t-46456/gb-core"
        LANGUAGES C)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(BUILD_SHARED_LIBS "Build gbcore as a shared library" OFF)
option(GB_BUILD_TESTS "Build the gbcore test suite" ${PROJECT_IS_TOP_LEVEL})
option(GB_BUILD_SAMPLES "Build the sample device executables" ${PROJECT_IS_TOP_LEVEL})
option(GB_BUILD_UDP "Build the optional POSIX/Winsock UDP socket adapter" ON)
option(GB_ENABLE_SANITIZERS "Build with Address/UB sanitizers (debug builds)" OFF)
option(GB_INSTALL "Generate install rules" ${PROJECT_IS_TOP_LEVEL})
option(GB_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

set(GB_TINYCORE_DIR "" CACHE PATH
        "Path to a tiny-core source tree (default: third_party/tiny-core)")
set(GB_TINYSPEC_DIR "" CACHE PATH
        "Path to a tiny-spec source tree (default: third_party/tiny-spec)")

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_C_STANDARD 99)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
endif()

# ---------------------------------------------------------------------------
# Dependencies: tiny-core (bundled submodule, installed package or explicit path)
# ---------------------------------------------------------------------------
if(NOT TARGET tinycore::tinycore)
    find_package(tinycore 1.0 QUIET)
endif()
if(NOT TARGET tinycore::tinycore)
    if(GB_TINYCORE_DIR)
        set(GB_TINYCORE_ROOT "${GB_TINYCORE_DIR}")
    else()
        set(GB_TINYCORE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tiny-core")
    endif()
    if(NOT EXISTS "${GB_TINYCORE_ROOT}/CMakeLists.txt")
        message(FATAL_ERROR
                "tiny-core was not found. Install it, set CMAKE_PREFIX_PATH, or point "
                "GB_TINYCORE_DIR at a tiny-core source tree (looked in ${GB_TINYCORE_ROOT}).")
    endif()
    set(TINYCORE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(TINYCORE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(TINYCORE_INSTALL ${GB_INSTALL} CACHE BOOL "" FORCE)
    add_subdirectory("${GB_TINYCORE_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/third_party/tiny-core")
endif()

# ---------------------------------------------------------------------------
# Dependencies: tiny-spec (generated device model contract + integration)
# ---------------------------------------------------------------------------
if(NOT TARGET tinyspec::tinyspec)
    find_package(tinyspec 1.4 QUIET)
endif()
if(NOT TARGET tinyspec::tinyspec)
    if(GB_TINYSPEC_DIR)
        set(GB_TINYSPEC_ROOT "${GB_TINYSPEC_DIR}")
    else()
        set(GB_TINYSPEC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tiny-spec")
    endif()
    if(NOT EXISTS "${GB_TINYSPEC_ROOT}/CMakeLists.txt")
        message(FATAL_ERROR
                "tiny-spec was not found. Install it, set CMAKE_PREFIX_PATH, or point "
                "GB_TINYSPEC_DIR at a tiny-spec source tree (looked in ${GB_TINYSPEC_ROOT}).")
    endif()
    set(TINYSPEC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(TINYSPEC_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
    set(TINYSPEC_INSTALL ${GB_INSTALL} CACHE BOOL "" FORCE)
    set(TINYSPEC_ENABLE_SANITIZERS ${GB_ENABLE_SANITIZERS} CACHE BOOL "" FORCE)
    add_subdirectory("${GB_TINYSPEC_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/third_party/tiny-spec")
endif()

# ---------------------------------------------------------------------------
# Warnings helper
# ---------------------------------------------------------------------------
function(gb_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        if(GB_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Wshadow
                -Wconversion
                -Wsign-conversion
                -Wcast-qual
                -Wformat=2
                -Wundef
                -Wpointer-arith
                -Wstrict-prototypes
                -Wmissing-prototypes)
        if(GB_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
    if(GB_ENABLE_SANITIZERS AND NOT MSVC)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Core library
# ---------------------------------------------------------------------------
set(GB_CORE_SOURCES
        src/platform/gb_platform.c
        src/crypto/gb_sha256.c
        src/crypto/gb_aes_ccm.c
        src/crypto/gb_p256.c
        src/crypto/gb_spake2.c
        src/crypto/gb_credentials.c
        src/codec/gb_codec.c
        src/model/gb_model.c
        src/qr/gb_qr.c
        src/transport/gb_transport.c
        src/transport/gb_session.c
        src/stack/gb_server.c
        src/stack/gb_server_association.c
        src/stack/gb_server_session.c
        src/stack/gb_server_business.c)

add_library(gbcore ${GB_CORE_SOURCES})
add_library(gbcore::gbcore ALIAS gbcore)

set_target_properties(gbcore PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR})

target_include_directories(gbcore
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/crypto
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stack)

target_link_libraries(gbcore PRIVATE tinycore::tinycore)

if(UNIX)
    target_link_libraries(gbcore PRIVATE m)
endif()
if(WIN32)
    target_link_libraries(gbcore PRIVATE bcrypt)
endif()

gb_apply_warnings(gbcore)

# ---------------------------------------------------------------------------
# TinySpec device integration (generated device model <-> GB/T 46456 server)
# ---------------------------------------------------------------------------
add_library(gbdevice src/device/gb_device.c)
add_library(gbcore::device ALIAS gbdevice)
set_target_properties(gbdevice PROPERTIES
        EXPORT_NAME device
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
        POSITION_INDEPENDENT_CODE ON
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR})
target_include_directories(gbdevice
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(gbdevice PUBLIC gbcore tinyspec::tinyspec)
gb_apply_warnings(gbdevice)

# Optional UDP socket adapter (POSIX sockets / Winsock2). MCU and RTOS targets
# can omit this module and feed gb_server_handle_datagram() from their own stack.
if(GB_BUILD_UDP)
    add_library(gbudp src/platform/gb_udp.c)
    add_library(gbcore::udp ALIAS gbudp)
    set_target_properties(gbudp PROPERTIES
            EXPORT_NAME udp
            C_STANDARD 99
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
            POSITION_INDEPENDENT_CODE ON
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR})
    target_include_directories(gbudp
            PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    target_link_libraries(gbudp PUBLIC gbcore)
    if(WIN32)
        target_link_libraries(gbudp PRIVATE ws2_32)
    endif()
    gb_apply_warnings(gbudp)
endif()

# ---------------------------------------------------------------------------
# Tests / samples
# ---------------------------------------------------------------------------
if(GB_BUILD_TESTS)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()

if(GB_BUILD_SAMPLES)
    add_subdirectory(samples)
endif()

# ---------------------------------------------------------------------------
# Install / package config
# ---------------------------------------------------------------------------
if(GB_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    set(GB_INSTALL_TARGETS gbcore gbdevice)
    if(GB_BUILD_UDP)
        list(APPEND GB_INSTALL_TARGETS gbudp)
    endif()

    install(TARGETS ${GB_INSTALL_TARGETS}
            EXPORT gbcoreTargets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

    install(DIRECTORY include/gbcore
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
            FILES_MATCHING PATTERN "*.h")

    install(EXPORT gbcoreTargets
            FILE gbcoreTargets.cmake
            NAMESPACE gbcore::
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/gbcore)

    configure_package_config_file(
            ${CMAKE_CURRENT_SOURCE_DIR}/cmake/gbcoreConfig.cmake.in
            ${CMAKE_CURRENT_BINARY_DIR}/gbcoreConfig.cmake
            INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/gbcore)

    write_basic_package_version_file(
            ${CMAKE_CURRENT_BINARY_DIR}/gbcoreConfigVersion.cmake
            VERSION ${PROJECT_VERSION}
            COMPATIBILITY SameMajorVersion)

    install(FILES
            ${CMAKE_CURRENT_BINARY_DIR}/gbcoreConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/gbcoreConfigVersion.cmake
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/gbcore)
endif()
