add_library(gb_sample_common STATIC
        common/gb_sample.c)
set_target_properties(gb_sample_common PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF)
target_include_directories(gb_sample_common PUBLIC common)
target_link_libraries(gb_sample_common PUBLIC gbbridge gbcore)
if(GB_BUILD_UDP)
    target_link_libraries(gb_sample_common PUBLIC gbudp)
endif()
if(WIN32)
    target_compile_definitions(gb_sample_common PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
gb_apply_warnings(gb_sample_common)

if(NOT GB_BUILD_UDP)
    message(STATUS "gbcore: sample executables require GB_BUILD_UDP=ON")
else()
    foreach(sample lighting smart_socket temperature_sensor curtain)
        file(GLOB_RECURSE generated_sources
                "${CMAKE_CURRENT_SOURCE_DIR}/${sample}/gen/device/c/*.c")
        add_library(gb_sample_${sample}_gen STATIC
                ${sample}/gen/gb_model.c
                ${generated_sources})
        set_target_properties(gb_sample_${sample}_gen PROPERTIES
                C_STANDARD 99
                C_STANDARD_REQUIRED ON
                C_EXTENSIONS ON)
        target_include_directories(gb_sample_${sample}_gen PUBLIC
                "${CMAKE_CURRENT_SOURCE_DIR}/${sample}/gen"
                "${CMAKE_CURRENT_SOURCE_DIR}/${sample}/gen/device/c")
        target_link_libraries(gb_sample_${sample}_gen PUBLIC tinyspec::tinyspec PRIVATE gbcore)
        if(WIN32)
            target_compile_definitions(gb_sample_${sample}_gen PRIVATE _CRT_SECURE_NO_WARNINGS)
        endif()

        add_executable(gb_sample_${sample} ${sample}/main.c ${sample}/product_impl.c)
        set_target_properties(gb_sample_${sample} PROPERTIES
                C_STANDARD 99
                C_STANDARD_REQUIRED ON
                C_EXTENSIONS OFF)
        target_link_libraries(gb_sample_${sample} PRIVATE
                gb_sample_${sample}_gen gb_sample_common)
        if(WIN32)
            target_compile_definitions(gb_sample_${sample} PRIVATE _CRT_SECURE_NO_WARNINGS)
        endif()
        gb_apply_warnings(gb_sample_${sample})
    endforeach()
endif()
