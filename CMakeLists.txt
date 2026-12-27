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

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_C_STANDARD 99)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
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
        src/base/ret/gb_ret.c
        src/base/buffer/gb_buffer.c
        src/base/buffer/gb_byte_buffer.c
        src/base/buffer/gb_cycle_buffer.c
        src/base/container/gb_list.c
        src/base/container/gb_map_item.c
        src/base/container/gb_map.c
        src/base/container/gb_queue.c
        src/base/json/gb_json_array.c
        src/base/json/gb_json_boolean.c
        src/base/json/gb_json_decoder.c
        src/base/json/gb_json_definitions.c
        src/base/json/gb_json_encoder.c
        src/base/json/gb_json_number.c
        src/base/json/gb_json_object.c
        src/base/json/gb_json_string.c
        src/base/json/gb_json_token.c
        src/base/json/gb_json_tokenizer.c
        src/base/json/gb_json_value.c
        src/base/log/gb_log.c
        src/base/log/gb_print_binary.c
        src/base/portable/gb_alloc.c
        src/base/portable/gb_strdup.c
        src/base/portable/gb_time.c
        src/base/string/gb_buffer_append.c
        src/base/string/gb_char_util.c
        src/base/string/gb_str_equal.c
        src/base/string/gb_str_split.c
        src/base/string/gb_string_array.c
        src/base/string/gb_strnlen.c
        src/base/string/gb_url_split.c
        src/model/device/gb_access.c
        src/model/device/gb_action.c
        src/model/device/gb_argument.c
        src/model/device/gb_device.c
        src/model/device/gb_event.c
        src/model/device/gb_format.c
        src/model/device/gb_property.c
        src/model/device/gb_service.c
        src/model/device/gb_urn_type.c
        src/model/device/gb_urn.c
        src/model/device/gb_value_list.c
        src/model/device/gb_value_range.c
        src/model/operation/gb_action_operation.c
        src/model/operation/gb_action_operations.c
        src/model/operation/gb_argument_operation.c
        src/model/operation/gb_combination_value.c
        src/model/operation/gb_event_operation.c
        src/model/operation/gb_property_operation.c
        src/model/operation/gb_property_operations.c
        src/model/product/gb_product.c
        src/model/product/gb_product_operator.c
        src/model/xid/gb_xid3_codec.c
        src/stack/platform/gb_platform.c
        src/stack/crypto/gb_sha256.c
        src/stack/crypto/gb_aes_ccm.c
        src/stack/crypto/gb_p256.c
        src/stack/crypto/gb_spake2.c
        src/stack/crypto/gb_credentials.c
        src/stack/codec/gb_codec.c
        src/stack/qr/gb_qr.c
        src/stack/mdns/gb_mdns.c
        src/stack/transport/gb_transport.c
        src/stack/transport/gb_session.c
        src/stack/ble/gb_ble.c
        src/stack/support/gb_runtime.c
        src/stack/server/gb_server.c
        src/stack/server/gb_server_association.c
        src/stack/server/gb_server_session.c
        src/stack/server/gb_server_business.c
        src/stack/server/gb_server_netconfig.c
        src/stack/server/gb_server_ota.c)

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
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stack/crypto
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stack/support
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stack/server)

if(UNIX)
    target_link_libraries(gbcore PRIVATE m)
endif()
if(WIN32)
    target_link_libraries(gbcore PRIVATE bcrypt)
endif()

gb_apply_warnings(gbcore)

# ---------------------------------------------------------------------------
# Device integration (generated GbProduct model <-> GB/T 46456 server)
# ---------------------------------------------------------------------------
add_library(gbdevice src/stack/device/gb_device.c)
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
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stack/support
        ${CMAKE_CURRENT_SOURCE_DIR}/src/stack/server)
target_link_libraries(gbdevice PUBLIC gbcore)
gb_apply_warnings(gbdevice)

# Optional UDP socket adapter (POSIX sockets / Winsock2). MCU and RTOS targets
# can omit this module and feed gb_server_handle_datagram() from their own stack.
if(GB_BUILD_UDP)
    add_library(gbudp
            src/stack/platform/gb_udp.c
            src/stack/platform/gb_mdns_service.c)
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
