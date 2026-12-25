set(GB_TEST_SOURCES
    test_codec.c
    test_crypto.c
    test_transport.c
    test_stack.c
)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json")
    set(GB_TEST_CREDENTIALS_JSON "${CMAKE_CURRENT_SOURCE_DIR}/../gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json")
    set(GB_TEST_CREDENTIALS_JSON "${CMAKE_CURRENT_SOURCE_DIR}/../../gb-core-swift/Sources/GBCrypto/Resources/test_credentials.json")
else()
    set(GB_TEST_CREDENTIALS_JSON "")
endif()

foreach(test_name codec crypto transport stack)
    set(target gb_test_${test_name})
    add_executable(${target} test_${test_name}.c)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../src/crypto"
    )
    target_link_libraries(${target} PRIVATE gbcore)
    if(NOT MSVC)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(GB_ENABLE_SANITIZERS)
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
    if(NOT "${GB_TEST_CREDENTIALS_JSON}" STREQUAL "")
        target_compile_definitions(${target} PRIVATE
            GB_TEST_CREDENTIALS_JSON="${GB_TEST_CREDENTIALS_JSON}")
    endif()
    add_test(NAME test_${test_name} COMMAND ${target})
endforeach()

# Bridge integration test: generated lighting product + gbbridge + gb_server.
file(GLOB_RECURSE GB_TEST_BRIDGE_GEN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/../samples/lighting/gen/device/c/*.c")
add_library(gb_test_bridge_gen STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../samples/lighting/gen/gb_model.c"
    ${GB_TEST_BRIDGE_GEN_SOURCES})
set_target_properties(gb_test_bridge_gen PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON)
target_include_directories(gb_test_bridge_gen PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/../samples/lighting/gen"
    "${CMAKE_CURRENT_SOURCE_DIR}/../samples/lighting/gen/device/c")
target_link_libraries(gb_test_bridge_gen PUBLIC tinyspec::tinyspec PRIVATE gbcore)
if(WIN32)
    target_compile_definitions(gb_test_bridge_gen PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

add_executable(gb_test_bridge test_bridge.c)
set_target_properties(gb_test_bridge PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
target_include_directories(gb_test_bridge PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../src/stack")
target_link_libraries(gb_test_bridge PRIVATE
    gb_test_bridge_gen gbbridge gbcore)
if(NOT MSVC)
    target_compile_options(gb_test_bridge PRIVATE -Wall -Wextra -Wpedantic)
    if(GB_ENABLE_SANITIZERS)
        target_compile_options(gb_test_bridge PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(gb_test_bridge PRIVATE
            -fsanitize=address,undefined)
    endif()
endif()
add_test(NAME test_bridge COMMAND gb_test_bridge)
