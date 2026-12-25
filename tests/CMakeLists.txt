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
