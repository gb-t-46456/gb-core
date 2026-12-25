add_library(gb_sample_common STATIC
        common/gb_sample.c
        common/gb_sample_models.c)
set_target_properties(gb_sample_common PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF)
target_include_directories(gb_sample_common PUBLIC common)
target_link_libraries(gb_sample_common PUBLIC gbcore)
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
        add_executable(gb_sample_${sample} ${sample}/main.c)
        set_target_properties(gb_sample_${sample} PROPERTIES
                C_STANDARD 99
                C_STANDARD_REQUIRED ON
                C_EXTENSIONS OFF)
        target_link_libraries(gb_sample_${sample} PRIVATE gb_sample_common)
        if(WIN32)
            target_compile_definitions(gb_sample_${sample} PRIVATE _CRT_SECURE_NO_WARNINGS)
        endif()
        gb_apply_warnings(gb_sample_${sample})
    endforeach()
endif()
